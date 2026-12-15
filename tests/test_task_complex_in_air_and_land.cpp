// Host tests for CTaskComplexInAirAndLand
// (source/game/Task/TaskComplexInAirAndLand.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong
// and live only here. No libc/libm/std:: stubs; the
// Fall/GetUp vtables are weak externs in the .cpp and stay
// null here, so those vtable pointers read as 0x10.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexInAirAndLand.h"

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

Raw g_ped, g_sub, g_anim, g_matrix, g_playerData, g_pad;
void* g_subVtable[16];
int g_subType = 241;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
bool g_isPlayer = false;
void* g_padPtr = nullptr;
int16 g_walkLR = 0, g_walkUD = 0;
int g_walkLRCalls = 0, g_walkUDCalls = 0;
bool g_balaclava = false;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save, g_loadQueue;
std::vector<int32> g_loadSizes;
std::vector<int> g_loadFenceSeen;
// Recorded ctor arguments.
bool g_inAirArgs[3] = {};
int32 g_landAnim = -999;
void* g_climbEnt = nullptr;
float g_climbEdge[3] = {};
float g_climbHeading = 0;
int g_climbSurface = -1, g_climbHeight = -1;
bool g_climbForce = true;
// Recorded audio / event / anim-callback calls.
int g_audioCalls = 0, g_audioEvent = -1;
float g_audioA = -1, g_audioB = -1;
void* g_audioThis = nullptr;
int g_finishCbCalls = 0;
void* g_finishAnim = nullptr;
void* g_finishCb = nullptr;
void* g_finishData = reinterpret_cast<void*>(1);
int g_eventCtorCalls = 0, g_eventDtorCalls = 0, g_eventAddCalls = 0;
void* g_eventGroup = nullptr;
bool g_eventAddFlag = true;
alignas(8) char g_eventCopy[0x38];
int g_registerCalls = 0, g_cleanupCalls = 0;

void ResetFakes() {
    g_subType = 241;
    g_allocSizes.clear();
    g_isPlayer = false;
    g_padPtr = nullptr;
    g_walkLR = g_walkUD = 0;
    g_walkLRCalls = g_walkUDCalls = 0;
    g_balaclava = false;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_loadQueue.clear();
    g_loadSizes.clear();
    g_loadFenceSeen.clear();
    g_landAnim = -999;
    g_climbEnt = nullptr;
    g_climbSurface = g_climbHeight = -1;
    g_climbForce = true;
    g_audioCalls = 0;
    g_audioEvent = -1;
    g_finishCbCalls = 0;
    g_eventCtorCalls = g_eventDtorCalls = g_eventAddCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_anim.b, 0, sizeof(g_anim.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_playerData.b, 0, sizeof(g_playerData.b));
    std::memset(g_pad.b, 0, sizeof(g_pad.b));
    std::memset(g_eventCopy, 0, sizeof(g_eventCopy));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexInAirAndLand;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void SetAnim(uint16 animId) {
    Put<uint16>(g_anim.b, 0x44, animId);
    Put<void*>(g_sub.b, 0x28, g_anim.b);
}
void SetPlayerData(float f) {
    Put<void*>(g_playerData.b, 0x08, g_pad.b); // clothes desc
    Put<float>(g_playerData.b, 0x20, f);
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char vtEventSoundQuiet[0x80] asm("_ZTV16CEventSoundQuiet");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) uint32 stubTimerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 424242;
__attribute__((weak)) float stubMinStretchGrab
    asm("_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE") = 1.4f;
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    g_loadSizes.push_back(size);
    g_loadFenceSeen.push_back(useDataFence);
    assert(static_cast<int32>(g_loadQueue.size()) >= size);
    std::memcpy(data, g_loadQueue.data(), size);
    g_loadQueue.erase(g_loadQueue.begin(),
                      g_loadQueue.begin() + size);
}
// Mirrors the reversed ctor's field writes.
__attribute__((weak)) void StubInAirCtor(void* self, bool jump,
                                         bool falling, bool tumble)
    asm("_ZN16CTaskSimpleInAirC1Ebbb");
__attribute__((weak)) void StubInAirCtor(void* self, bool jump,
                                         bool falling,
                                         bool tumble) {
    g_inAirArgs[0] = jump;
    g_inAirArgs[1] = falling;
    g_inAirArgs[2] = tumble;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x28, nullptr);
    Put<float>(self, 0x30, 0.0f);
    Put<uint8>(self, 0x34,
               static_cast<uint8>((Get<uint8>(self, 0x34) & 0xF8) |
                                  (jump ? 1 : 0) |
                                  (falling ? 2 : 0) |
                                  (tumble ? 4 : 0)));
    Put<void*>(self, 0x48, nullptr);
}
__attribute__((weak)) void StubLandCtor(void* self, int32 animId)
    asm("_ZN15CTaskSimpleLandC1E11AnimationId");
__attribute__((weak)) void StubLandCtor(void* self, int32 animId) {
    g_landAnim = animId;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, animId);
    Put<uint8>(self, 0x1C,
               static_cast<uint8>((Get<uint8>(self, 0x1C) & 0xF8) |
                                  (animId == -1 ? 2 : 0) | 4));
}
__attribute__((weak)) void StubClimbCtor(void* self, void* ent,
                                         const float* edge,
                                         float heading,
                                         uint8 surface, int8 height,
                                         bool force)
    asm("_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab");
__attribute__((weak)) void StubClimbCtor(void* self, void* ent,
                                         const float* edge,
                                         float heading,
                                         uint8 surface, int8 height,
                                         bool force) {
    Put<void*>(self, 0x8, nullptr);
    g_climbEnt = ent;
    g_climbEdge[0] = edge[0];
    g_climbEdge[1] = edge[1];
    g_climbEdge[2] = edge[2];
    g_climbHeading = heading;
    g_climbSurface = surface;
    g_climbHeight = height;
    g_climbForce = force;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) int16 StubWalkLR(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
__attribute__((weak)) int16 StubWalkLR(void*) {
    ++g_walkLRCalls;
    return g_walkLR;
}
__attribute__((weak)) int16 StubWalkUD(void*)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
__attribute__((weak)) int16 StubWalkUD(void*) {
    ++g_walkUDCalls;
    return g_walkUD;
}
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void* StubGetPad(void*) asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* StubGetPad(void*) { return g_padPtr; }
void StubAudio(void* audio, int32 event, float a, float b, void*,
               uint8, int32, uint32)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
void StubAudio(void* audio, int32 event, float a, float b, void*,
               uint8, int32, uint32) {
    ++g_audioCalls;
    g_audioThis = audio;
    g_audioEvent = event;
    g_audioA = a;
    g_audioB = b;
}
bool StubBalaclava(void*)
    asm("_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv");
bool StubBalaclava(void*) { return g_balaclava; }
void StubSetFinish(void* anim, void* cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void StubSetFinish(void* anim, void* cb, void* data) {
    ++g_finishCbCalls;
    g_finishAnim = anim;
    g_finishCb = cb;
    g_finishData = data;
}
void StubDefaultCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCB(void*, void*) {}
void StubEventCtor(void*) asm("_ZN22CEventEditableResponseC2Ev");
void StubEventCtor(void*) { ++g_eventCtorCalls; }
void StubEventDtor(void*) asm("_ZN22CEventEditableResponseD2Ev");
void StubEventDtor(void*) { ++g_eventDtorCalls; }
void* StubGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGlobalGroup() {
    return reinterpret_cast<void*>(std::size_t(0x6000));
}
void StubEventAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventAdd(void* group, void* event, bool flag) {
    ++g_eventAddCalls;
    g_eventGroup = group;
    g_eventAddFlag = flag;
    std::memcpy(g_eventCopy, event, sizeof(g_eventCopy));
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
struct WrongTypeTask : Task {
    WrongTypeTask() : Task(false, false) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType; pad bytes untouched, clone
    // drops m_bDisableClimb (quirk).
    ResetFakes();
    {
        Task* task = new Task(true, false);
        assert(g_allocSizes.back() == 0x20);
        assert(task->GetTaskType() == 240);
        assert(task->m_bIsJumping == 1);
        assert(task->m_bIsFallingToDeath == 0);
        assert(task->m_bDisableClimb == 0);
        assert(task->m_pSubTask == nullptr);
        assert(task->m_pParent == nullptr);
        for (int i = 0x1B; i < 0x20; ++i)
            assert(Get<uint8>(task, i) == 0xAB);
        task->m_bDisableClimb = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_bIsJumping == 1);
        assert(clone->m_bDisableClimb == 0);
        delete clone;
        delete task;
    }

    // CreateFirstSubTask: InAir from the flag bytes, tumble off.
    ResetFakes();
    {
        Task* task = new Task(false, true);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x50);
        assert(!g_inAirArgs[0] && g_inAirArgs[1] &&
               !g_inAirArgs[2]);
        assert(Get<uint8>(sub, 0x34) == (0xA8 | 2)); // top bits kept
        std::free(sub);
        delete task;
    }

    // ControlSubTask: pass-through cases.
    ResetFakes();
    {
        Task* task = new Task(true, false);
        assert(task->ControlSubTask(Ped()) == nullptr);
        SetSub(task);
        g_subType = 242;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        g_subType = 241; // no climb entity yet
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        Put<void*>(g_sub.b, 0x48, g_pad.b); // climb entity
        task->m_bDisableClimb = 1;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        task->m_bDisableClimb = 0;
        task->m_bIsFallingToDeath = 1;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // ControlSubTask: climb swap, height 3 below
    // ms_fMinForStretchGrab - 0.3f, 0 at/above it (quirk).
    ResetFakes();
    {
        Task* task = new Task(true, false);
        SetSub(task);
        Put<void*>(g_sub.b, 0x48, g_pad.b);
        Put<float>(g_sub.b, 0x10, 10.0f); // edge x
        Put<float>(g_sub.b, 0x14, 20.0f); // edge y
        Put<float>(g_sub.b, 0x18, 5.0f);  // edge z
        Put<float>(g_sub.b, 0x1C, 1.25f); // heading
        Put<uint8>(g_sub.b, 0x20, 7);     // surface
        Put<float>(g_ped.b, 0x10, 4.5f);  // ped z, no matrix
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_allocSizes.back() == 0x48);
        assert(g_climbEnt == g_pad.b);
        assert(g_climbEdge[0] == 10.0f && g_climbEdge[2] == 5.0f);
        assert(g_climbHeading == 1.25f && g_climbSurface == 7);
        assert(g_climbHeight == 3 && !g_climbForce);
        std::free(sub);
        // Matrix position wins over the ped vector.
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x38, 3.0f); // diff 2.0 >= 1.1
        sub = task->ControlSubTask(Ped());
        assert(g_climbHeight == 0);
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask: 207 -> GetUp, other types -> nullptr.
    ResetFakes();
    {
        Task* task = new Task(true, false);
        SetSub(task);
        g_subType = 207;
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x20);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        assert(Get<uint16>(sub, 0x10) == 0);
        assert(Get<uint8>(sub, 0x12) == 0xAB); // untouched
        assert(Get<void*>(sub, 0x18) == nullptr);
        std::free(sub);
        g_subType = 999;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }

    // CreateNextSubTask: falling to death finishes the anim
    // and picks Land 26 / dont-play by velocity z; no audio.
    ResetFakes();
    {
        Task* task = new Task(false, true);
        SetSub(task);
        SetAnim(0x79);
        Put<uint16>(g_anim.b, 0x46, 1);
        Put<float>(g_ped.b, 0x70, -0.5f);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 26);
        assert(Get<uint16>(g_anim.b, 0x46) == (1 | 4));
        assert(Get<float>(g_anim.b, 0x34) == -8.0f);
        assert(g_finishCbCalls == 1 &&
               g_finishAnim == g_anim.b &&
               g_finishCb ==
                   reinterpret_cast<void*>(&StubDefaultCB) &&
               g_finishData == nullptr);
        assert(Get<void*>(g_sub.b, 0x28) == nullptr);
        assert(g_audioCalls == 0 && g_eventAddCalls == 0);
        std::free(sub);
        Put<float>(g_ped.b, 0x70, -0.1f); // boundary: dont-play
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == -1);
        assert(Get<uint8>(sub, 0x1C) == (0xA8 | 2 | 4));
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask: fall anim + hard fall -> Fall task,
    // audio 59, sound-quiet radius 60 (75 with balaclava).
    ResetFakes();
    {
        Task* task = new Task(true, false);
        SetSub(task);
        SetAnim(0x78);
        Put<float>(g_sub.b, 0x30, -0.5f); // fall velocity
        SetPlayerData(0.0f);
        Put<float>(g_ped.b, 0x08, 1.0f);
        Put<float>(g_ped.b, 0x0C, 2.0f);
        Put<float>(g_ped.b, 0x10, 3.0f);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x30);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        assert(Get<uint8>(sub, 0x10) == 0);
        assert(Get<uint8>(sub, 0x11) == 0xAB); // untouched
        assert(Get<int32>(sub, 0x14) == 26);
        assert(Get<int32>(sub, 0x18) == 0);
        assert(Get<void*>(sub, 0x20) == nullptr);
        assert(Get<int32>(sub, 0x28) == 700);
        assert(Get<int32>(sub, 0x2C) == 700);
        assert(g_audioCalls == 1 && g_audioEvent == 59);
        assert(g_audioThis == g_ped.b + 0x198);
        assert(g_audioA == 0.0f && g_audioB == 1.0f);
        assert(g_eventAddCalls == 1 && !g_eventAddFlag);
        assert(g_eventGroup ==
               reinterpret_cast<void*>(std::size_t(0x6000)));
        assert(Get<void*>(g_eventCopy, 0x18) == g_ped.b);
        assert(Get<float>(g_eventCopy, 0x20) == 60.0f);
        assert(Get<uint32>(g_eventCopy, 0x24) == 424242);
        assert(Get<float>(g_eventCopy, 0x28) == 1.0f);
        assert(Get<float>(g_eventCopy, 0x30) == 3.0f);
        assert(g_registerCalls == 1 && g_cleanupCalls == 1);
        assert(g_eventCtorCalls == 1 && g_eventDtorCalls == 1);
        std::free(sub);
        g_balaclava = true;
        Put<float>(g_sub.b, 0x30, -0.4f); // boundary: soft land
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 123);
        assert(Get<float>(g_eventCopy, 0x20) == 75.0f);
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask: plain land paths (audio 58, radius
    // 55/70; no player data -> no event).
    ResetFakes();
    {
        Task* task = new Task(true, false);
        SetSub(task);
        CTask* sub = task->CreateNextSubTask(Ped()); // non-player
        assert(g_landAnim == 122 && g_audioEvent == 58);
        assert(g_eventAddCalls == 0); // no player data
        std::free(sub);

        g_isPlayer = true;
        g_padPtr = g_pad.b;
        SetPlayerData(2.0f);
        SetAnim(9); // anim 9 -> land anim 10
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 10);
        assert(Get<float>(g_eventCopy, 0x20) == 55.0f);
        std::free(sub);

        SetAnim(0x76);
        g_walkLR = 5; // stick pushed -> roll land 119
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 119 && g_walkUDCalls == 0);
        std::free(sub);
        g_walkLR = 0;
        g_walkUD = -3;
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 119);
        std::free(sub);
        g_walkUD = 0; // stick centred -> 122
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 122);
        std::free(sub);
        g_walkLR = 5;
        SetPlayerData(1.5f); // boundary: not > 1.5 -> 122
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 122);
        std::free(sub);
        g_padPtr = nullptr; // no pad -> 122, player data kept
        SetPlayerData(2.0f);
        sub = task->CreateNextSubTask(Ped());
        assert(g_landAnim == 122);
        std::free(sub);
        delete task;
    }

    // Serialize: type + two flag bytes (disable-climb not
    // saved), fence before each write; wrong type errors.
    ResetFakes();
    {
        useDataFence = 1;
        Task* task = new Task(true, false);
        task->m_bDisableClimb = 1;
        task->Serialize();
        assert(g_save.size() == 6);
        assert(Get<int32>(g_save.data(), 0) == 240);
        assert(g_save[4] == 1 && g_save[5] == 0);
        assert(g_fenceCalls == 3);
        delete task;
        WrongTypeTask wrong;
        wrong.Serialize();
        assert(g_serializeErrors == 1);
        assert(g_errorExpected == 240 && g_errorActual == 999);
        useDataFence = 0;
    }

    // CreateTask: fence-guarded byte loads, in order.
    ResetFakes();
    {
        useDataFence = 1;
        g_loadQueue = {0, 0, 1, 0, 0, 0}; // fence,1, fence,0
        CTask* task = Task::CreateTask();
        auto* self = static_cast<Task*>(task);
        assert(self->m_bIsJumping == 1);
        assert(self->m_bIsFallingToDeath == 0);
        assert(g_loadSizes.size() == 4);
        assert(g_loadSizes[0] == 2 && g_loadSizes[1] == 1 &&
               g_loadSizes[2] == 2 && g_loadSizes[3] == 1);
        // Fence word is loaded with UseDataFence cleared.
        assert(g_loadFenceSeen[0] == 0 && g_loadFenceSeen[1] == 1);
        assert(useDataFence == 1); // restored
        delete self;
        useDataFence = 0;
    }

    std::printf("test_task_complex_in_air_and_land: OK\n");
    return 0;
}
