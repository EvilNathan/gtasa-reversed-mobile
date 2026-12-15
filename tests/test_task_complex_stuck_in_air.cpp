// Host tests for CTaskComplexStuckInAir
// (source/game/Task/TaskComplexStuckInAir.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong
// and live only here. No libc/libm/std:: stubs: rand (flee
// side), malloc/free (Serialize) are the real ones.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexStuckInAir.h"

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

// Fake subtask: vtable slots 3 GetSubTask, 5 GetTaskType,
// 7 MakeAbortable. Byte at +0x10 is the Fall flag the 208
// control path tests; type/sub/counters live higher up.
void* g_fakeVtable[16];
int32 FakeType(const void* self) { return Get<int32>(self, 0x18); }
void* FakeGetSub(void* self) {
    Put<int32>(self, 0x30, Get<int32>(self, 0x30) + 1);
    return Get<void*>(self, 0x20);
}
bool FakeAbort(void* self, void* ped, int32 prio,
               const void* event) {
    Put<int32>(self, 0x28, Get<int32>(self, 0x28) + 1);
    Put<void*>(self, 0x38, ped);
    Put<int32>(self, 0x40, prio);
    Put<const void*>(self, 0x48, event);
    return true;
}
void InitFake(Raw& raw, int32 type, void* sub = nullptr,
              uint8 fallByte = 0) {
    std::memset(raw.b, 0, sizeof(raw.b));
    Put<void*>(raw.b, 0, g_fakeVtable);
    Put<uint8>(raw.b, 0x10, fallByte);
    Put<int32>(raw.b, 0x18, type);
    Put<void*>(raw.b, 0x20, sub);
}

Raw g_ped, g_intel, g_matrix, g_clump, g_playerData, g_pad;
Raw g_sub, g_sub2, g_sub3;
Raw g_assoc[6];
void* g_assocPtr[6];
std::vector<std::size_t> g_allocSizes;
void* g_padPtr = nullptr;
int g_getPadCalls = 0;
int16 g_walkLR = 0, g_walkUD = 0;
void* g_walkPad = nullptr;
bool g_jump = false;
int g_angleCalls = 0;
float g_angleArgs[4] = {};
float g_angleResult = 0.0f;
int g_limitCalls = 0;
float g_limitArg = 0.0f;
std::vector<uint32> g_assocIds;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save;
// Recorded ctor arguments.
int32 g_standTime = -1;
bool g_standA = true, g_standB = true;
float g_standRadius = -1.0f;
int32 g_fallAnim = -1, g_fallGroup = -1, g_fallDown = -1;
int32 g_jumpForce = 999;
float g_fleeVec[3] = {};
bool g_fleeScream = true;
float g_fleeDist = -1.0f;
int32 g_fleeTime = -1;

void ResetFakes() {
    g_allocSizes.clear();
    g_padPtr = nullptr;
    g_getPadCalls = 0;
    g_walkLR = g_walkUD = 0;
    g_walkPad = nullptr;
    g_jump = false;
    g_angleCalls = 0;
    g_angleResult = 0.0f;
    g_limitCalls = 0;
    g_assocIds.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_standTime = -1;
    g_fallAnim = g_fallGroup = g_fallDown = -1;
    g_jumpForce = 999;
    g_fleeScream = true;
    g_fleeDist = -1.0f;
    g_fleeTime = -1;
    for (Raw* r : {&g_ped, &g_intel, &g_matrix, &g_clump,
                   &g_playerData, &g_pad})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    for (int i = 0; i < 6; ++i) {
        std::memset(g_assoc[i].b, 0, sizeof(g_assoc[i].b));
        g_assocPtr[i] = g_assoc[i].b;
    }
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[3] = reinterpret_cast<void*>(&FakeGetSub);
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_fakeVtable[7] = reinterpret_cast<void*>(&FakeAbort);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexStuckInAir;
void SetStuck(uint16 stuck) {
    Put<uint16>(g_intel.b, 0x410, 7); // m_nStuckCounter
    Put<uint16>(g_intel.b, 0x412, stuck);
}
void SetPlayer(bool on) {
    Put<void*>(g_ped.b, 0x540, on ? g_playerData.b : nullptr);
}
void SetFlags(uint64 flags) { Put<uint64>(g_ped.b, 0x584, flags); }
uint64 Flags() { return Get<uint64>(g_ped.b, 0x584); }
void SetMatrix() {
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    // Basis B at +0x00, basis A at +0x10, position at +0x30.
    Put<float>(g_matrix.b, 0x00, 10.0f);
    Put<float>(g_matrix.b, 0x04, 20.0f);
    Put<float>(g_matrix.b, 0x08, 30.0f);
    Put<float>(g_matrix.b, 0x10, 2.0f);
    Put<float>(g_matrix.b, 0x14, 4.0f);
    Put<float>(g_matrix.b, 0x18, 6.0f);
    Put<float>(g_matrix.b, 0x30, 100.0f);
    Put<float>(g_matrix.b, 0x34, 200.0f);
    Put<float>(g_matrix.b, 0x38, 300.0f);
}
Task* MakeTask(int32 subType) {
    Task* task = new Task();
    InitFake(g_sub, subType);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char theCamera[0x200] asm("TheCamera");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubFallCtor(void* self, int32 anim,
                                        int32 group, int32 down)
    asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi");
__attribute__((weak)) void StubFallCtor(void* self, int32 anim,
                                        int32 group, int32 down) {
    g_fallAnim = anim;
    g_fallGroup = group;
    g_fallDown = down;
    Put<int32>(self, 0x18, anim);
    Put<int32>(self, 0x1C, group);
    Put<int32>(self, 0x20, down);
}
__attribute__((weak)) void StubJumpCtor(void* self, int32 force)
    asm("_ZN16CTaskComplexJumpC1Ei");
__attribute__((weak)) void StubJumpCtor(void* self, int32 force) {
    g_jumpForce = force;
    Put<int32>(self, 0x18, force);
    Put<uint8>(self, 0x1C, 0);
}
__attribute__((weak)) void StubFleeCtor(void* self,
                                        const float* vec,
                                        bool scream, float dist,
                                        int32 time)
    asm("_ZN21CTaskComplexFleePointC1ERK7CVectorbfi");
__attribute__((weak)) void StubFleeCtor(void* self,
                                        const float* vec,
                                        bool scream, float dist,
                                        int32 time) {
    g_fleeVec[0] = vec[0];
    g_fleeVec[1] = vec[1];
    g_fleeVec[2] = vec[2];
    g_fleeScream = scream;
    g_fleeDist = dist;
    g_fleeTime = time;
    Put<float>(self, 0x18, vec[0]);
}
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void*) {
    ++g_getPadCalls;
    return g_padPtr;
}
__attribute__((weak)) int16 StubWalkLR(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
__attribute__((weak)) int16 StubWalkLR(void* pad) {
    g_walkPad = pad;
    return g_walkLR;
}
__attribute__((weak)) int16 StubWalkUD(void*)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
__attribute__((weak)) int16 StubWalkUD(void*) { return g_walkUD; }
__attribute__((weak)) bool StubJumpJustDown(void*)
    asm("_ZN4CPad12JumpJustDownEv");
__attribute__((weak)) bool StubJumpJustDown(void*) {
    return g_jump;
}
__attribute__((weak)) float StubAngle(float x1, float y1, float x2,
                                      float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float x1, float y1, float x2,
                                      float y2) {
    ++g_angleCalls;
    g_angleArgs[0] = x1;
    g_angleArgs[1] = y1;
    g_angleArgs[2] = x2;
    g_angleArgs[3] = y2;
    return g_angleResult;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    ++g_limitCalls;
    g_limitArg = angle;
    return angle;
}
__attribute__((weak)) void* StubAssoc(void*, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubAssoc(void*, uint32 animId) {
    g_assocIds.push_back(animId);
    if (animId >= 0x74 && animId <= 0x79)
        return g_assocPtr[animId - 0x74];
    return nullptr;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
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
void StubStandStillCtor(void* self, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    g_standTime = time;
    g_standA = a;
    g_standB = b;
    g_standRadius = radius;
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
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = new Task();
        assert(g_allocSizes.back() == 0x18);
        assert(task->GetTaskType() == 515);
        assert(task->m_pParent == nullptr);
        assert(task->m_pSubTask == nullptr);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(g_allocSizes.back() == 0x18);
        assert(clone != task && clone->GetTaskType() == 515);
        delete clone;
        delete task;
    }

    // CreateFirstSubTask: stuck == 2 -> FallAndGetUp (stuck
    // cleared, no ped flag); otherwise StandStill + flag bit0.
    ResetFakes();
    {
        Task* task = new Task();
        SetStuck(2);
        SetFlags(0x200);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x28);
        assert(g_fallAnim == 26 && g_fallGroup == 0 &&
               g_fallDown == 1000);
        assert(Get<int32>(g_intel.b, 0x410) == 0);
        assert(Flags() == 0x200); // no flag on the 208 path
        std::free(sub);
        SetStuck(1);
        sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x28);
        assert(g_standTime == 5000 && !g_standA && !g_standB &&
               g_standRadius == 8.0f);
        assert(Flags() == 0x201);
        std::free(sub);
        SetStuck(0);
        sub = task->CreateFirstSubTask(Ped());
        assert(g_standTime == 5000);
        std::free(sub);
        delete task;
    }

    // CreateSubTask: 211 Jump, 1302/other nullptr, 908 flee
    // point side from real rand() & 1 (both parities).
    ResetFakes();
    {
        Task* task = new Task();
        SetStuck(3);
        CTask* sub = task->CreateSubTask(211, Ped());
        assert(g_allocSizes.back() == 0x20);
        assert(g_jumpForce == -1);
        assert(Get<int32>(sub, 0x18) == -1);
        assert(Get<uint8>(sub, 0x1C) == 0);
        assert(Get<uint8>(sub, 0x1D) == 0xAB); // untouched
        assert(Get<int32>(g_intel.b, 0x410) == 0);
        assert(Flags() & 1);
        std::free(sub);
        assert(task->CreateSubTask(1302, Ped()) == nullptr);
        assert(task->CreateSubTask(999, Ped()) == nullptr);

        SetMatrix();
        int seedEven = -1, seedOdd = -1;
        for (int s = 1; s < 1000 && (seedEven < 0 || seedOdd < 0);
             ++s) {
            std::srand(static_cast<unsigned>(s));
            if (std::rand() & 1)
                seedOdd = s;
            else
                seedEven = s;
        }
        assert(seedEven > 0 && seedOdd > 0);
        // base = pos - 0.5*A = (99,198,297); +/- 0.5*B =
        // (5,10,15).
        std::srand(static_cast<unsigned>(seedOdd));
        sub = task->CreateSubTask(908, Ped());
        assert(g_allocSizes.back() == 0x48);
        assert(g_fleeVec[0] == 104.0f && g_fleeVec[1] == 208.0f &&
               g_fleeVec[2] == 312.0f);
        assert(!g_fleeScream && g_fleeDist == 5.0f &&
               g_fleeTime == 10000);
        std::free(sub);
        std::srand(static_cast<unsigned>(seedEven));
        sub = task->CreateSubTask(908, Ped());
        assert(g_fleeVec[0] == 94.0f && g_fleeVec[1] == 188.0f &&
               g_fleeVec[2] == 282.0f);
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask state table.
    ResetFakes();
    {
        // 203: stuck 0 -> terminal; player -> 203; else 211.
        Task* task = MakeTask(203);
        SetStuck(0);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        SetStuck(1);
        SetPlayer(true);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_standTime == 5000);
        std::free(sub);
        SetPlayer(false);
        sub = task->CreateNextSubTask(Ped());
        assert(g_jumpForce == -1);
        assert(Get<int32>(g_intel.b, 0x410) == 0);
        std::free(sub);
        delete task;

        // 208 / 908: stuck 0 -> terminal, else 203.
        for (int32 type : {208, 908}) {
            task = MakeTask(type);
            SetStuck(0);
            assert(task->CreateNextSubTask(Ped()) == nullptr);
            SetStuck(3);
            sub = task->CreateNextSubTask(Ped());
            assert(g_standTime == 5000);
            std::free(sub);
            delete task;
        }

        // 211: stuck -> 203; stuck 0 + player -> terminal;
        // stuck 0, no player -> 908 flee.
        task = MakeTask(211);
        SetStuck(1);
        sub = task->CreateNextSubTask(Ped());
        assert(g_standTime == 5000);
        std::free(sub);
        SetStuck(0);
        SetPlayer(true);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        SetPlayer(false);
        SetMatrix();
        std::srand(1);
        sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x48);
        assert(g_fleeTime == 10000);
        std::free(sub);
        delete task;

        task = MakeTask(999);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }

    // ControlSubTask: unknown type passes through, no abort.
    ResetFakes();
    {
        Task* task = MakeTask(999);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<int32>(g_sub.b, 0x28) == 0);
        delete task;
    }

    // ControlSubTask 208: flag bit0 only when sub-subtask is
    // a Fall (207) with byte +0x10 set and stuck != 0;
    // GetSubTask re-issued per check (quirk).
    ResetFakes();
    {
        Task* task = MakeTask(208);
        InitFake(g_sub2, 207, nullptr, 1);
        Put<void*>(g_sub.b, 0x20, g_sub2.b);
        SetStuck(1);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Flags() & 1);
        assert(Get<int32>(g_sub.b, 0x30) == 3);
        assert(Get<int32>(g_sub.b, 0x28) == 0); // no abort
        SetFlags(0);
        Put<uint8>(g_sub2.b, 0x10, 0);
        task->ControlSubTask(Ped());
        assert(!(Flags() & 1));
        Put<uint8>(g_sub2.b, 0x10, 1);
        SetStuck(0);
        task->ControlSubTask(Ped());
        assert(!(Flags() & 1));
        SetStuck(1);
        Put<int32>(g_sub2.b, 0x18, 241); // not a Fall
        Put<int32>(g_sub.b, 0x30, 0);
        task->ControlSubTask(Ped());
        assert(!(Flags() & 1));
        assert(Get<int32>(g_sub.b, 0x30) == 2);
        Put<void*>(g_sub.b, 0x20, nullptr);
        Put<int32>(g_sub.b, 0x30, 0);
        task->ControlSubTask(Ped());
        assert(Get<int32>(g_sub.b, 0x30) == 1);
        delete task;
    }

    // ControlSubTask 908: stuck -> StandStill + abort old.
    ResetFakes();
    {
        Task* task = MakeTask(908);
        SetStuck(0);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        SetStuck(2);
        CTask* sub = task->ControlSubTask(Ped());
        assert(sub != reinterpret_cast<CTask*>(g_sub.b));
        assert(g_standTime == 5000 && (Flags() & 1));
        assert(Get<int32>(g_sub.b, 0x28) == 1);
        assert(Get<void*>(g_sub.b, 0x38) == g_ped.b);
        assert(Get<int32>(g_sub.b, 0x40) == 1);
        assert(Get<void*>(g_sub.b, 0x48) == nullptr);
        std::free(sub);
        delete task;
    }

    // ControlSubTask 211: InAir (241) at depth 1 or 2 +
    // stuck -> StandStill; repeated GetSubTask calls pinned.
    ResetFakes();
    {
        Task* task = MakeTask(211);
        InitFake(g_sub2, 241);
        Put<void*>(g_sub.b, 0x20, g_sub2.b);
        SetStuck(0);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<int32>(g_sub.b, 0x30) == 0);
        SetStuck(1);
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_standTime == 5000);
        assert(Get<int32>(g_sub.b, 0x30) == 2);
        assert(Get<int32>(g_sub.b, 0x28) == 1); // aborted
        std::free(sub);

        InitFake(g_sub2, 999, g_sub3.b);
        InitFake(g_sub3, 241);
        Put<void*>(g_sub.b, 0x20, g_sub2.b);
        Put<int32>(g_sub.b, 0x28, 0);
        Put<int32>(g_sub.b, 0x30, 0);
        sub = task->ControlSubTask(Ped());
        assert(g_standTime == 5000);
        assert(Get<int32>(g_sub.b, 0x30) == 4);
        assert(Get<int32>(g_sub2.b, 0x30) == 2);
        std::free(sub);

        Put<int32>(g_sub3.b, 0x18, 999); // no InAir anywhere
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        Put<void*>(g_sub2.b, 0x20, nullptr);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        Put<void*>(g_sub.b, 0x20, nullptr);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // ControlSubTask 203, stuck 0: returns nullptr, aborts
    // old, no flag/anim side effects.
    ResetFakes();
    {
        Task* task = MakeTask(203);
        SetStuck(0);
        SetFlags(0x202);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(Get<int32>(g_sub.b, 0x28) == 1);
        assert(Flags() == 0x202);
        assert(g_assocIds.empty());
        delete task;
    }

    // ControlSubTask 203, no player data: flag bit9 cleared,
    // bit0 set, anims 116..121 faded per blend fields.
    ResetFakes();
    {
        Task* task = MakeTask(203);
        SetStuck(1);
        SetPlayer(false);
        SetFlags(0x600);
        auto setAssoc = [](int i, float amount, float delta) {
            Put<float>(g_assoc[i].b, 0x30, amount);
            Put<float>(g_assoc[i].b, 0x34, delta);
        };
        setAssoc(0, 1.0f, 0.5f);   // -> -8
        setAssoc(1, 0.0f, 0.5f);   // amount not > 0
        setAssoc(2, 1.0f, -1.0f);  // delta < 0
        g_assocPtr[3] = nullptr;   // no association
        setAssoc(4, -1.0f, 0.5f);  // amount < 0
        setAssoc(5, 2.0f, 0.0f);   // delta == 0 -> -8
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<int32>(g_sub.b, 0x28) == 0);
        assert(Flags() == 0x401);
        assert(g_assocIds.size() == 6);
        for (int i = 0; i < 6; ++i)
            assert(g_assocIds[i] == uint32(0x74 + i));
        assert(Get<float>(g_assoc[0].b, 0x34) == -8.0f);
        assert(Get<float>(g_assoc[1].b, 0x34) == 0.5f);
        assert(Get<float>(g_assoc[2].b, 0x34) == -1.0f);
        assert(Get<float>(g_assoc[5].b, 0x34) == -8.0f);
        assert(g_getPadCalls == 0);
        delete task;
    }

    // ControlSubTask 203, player: pad steering sets desired
    // heading; centred stick skips it; jump swaps in a Jump
    // (stuck cleared, old aborted, anim fade still runs).
    ResetFakes();
    {
        Task* task = MakeTask(203);
        SetStuck(1);
        SetPlayer(true);
        g_padPtr = g_pad.b;
        g_walkLR = 10;
        g_walkUD = -20;
        g_angleResult = 1.0f;
        Put<float>(theCamera, 0x154, 0.25f);
        Put<float>(g_ped.b, 0x6C8, 9.0f);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_angleCalls == 1);
        assert(g_angleArgs[0] == 0.0f && g_angleArgs[1] == 0.0f &&
               g_angleArgs[2] == -10.0f &&
               g_angleArgs[3] == -20.0f);
        assert(g_limitCalls == 1 && g_limitArg == 0.75f);
        assert(Get<float>(g_ped.b, 0x6C8) == 0.75f);

        g_walkLR = g_walkUD = 0;
        task->ControlSubTask(Ped());
        assert(g_angleCalls == 1); // centred: no new angle

        g_jump = true;
        SetFlags(0x200);
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_jumpForce == -1);
        assert(Get<int32>(g_intel.b, 0x410) == 0);
        assert(Flags() == 0x001); // bit9 cleared, bit0 set
        assert(Get<int32>(g_sub.b, 0x28) == 1); // aborted
        assert(g_assocIds.size() == 18);        // fade each time
        std::free(sub);

        // Null pad is used unchecked (quirk): stubs see it.
        g_jump = false;
        g_padPtr = nullptr;
        SetStuck(1);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_walkPad == nullptr);
        delete task;
    }

    // Serialize: fence + type only; wrong type still saves,
    // then errors.
    ResetFakes();
    {
        useDataFence = 1;
        Task* task = new Task();
        task->Serialize();
        assert(g_save.size() == 4);
        assert(Get<int32>(g_save.data(), 0) == 515);
        assert(g_fenceCalls == 1);
        assert(g_serializeErrors == 0);
        delete task;
        WrongTypeTask wrong;
        wrong.Serialize();
        assert(g_save.size() == 8);
        assert(Get<int32>(g_save.data() + 4, 0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_errorExpected == 515 && g_errorActual == 999);
        useDataFence = 0;
        g_save.clear();
        Task plain;
        plain.Serialize();
        assert(g_fenceCalls == 2); // no fence when disabled
    }

    std::printf("test_task_complex_stuck_in_air: OK\n");
    return 0;
}
