// Host tests for CTaskComplexFallToDeath
// (source/game/Task/TaskComplexFallToDeath.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front), the rest are strong and live
// only here. No libc/libm/std:: stubs (malloc/free/rand/fabs
// are the real ones); the inline subtask vtables are weak
// externs in the .cpp and stay null here, so those vtable
// pointers read as 0x10. The base-class typeinfo is provided
// like the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>
#include <vector>

#include "game/Task/TaskComplexFallToDeath.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
void CheckVec(const CVector& v, float x, float y, float z) {
    assert(Near(v.x, x) && Near(v.y, y) && Near(v.z, z));
}

Raw g_ped, g_sub, g_matrix, g_assoc, g_entity;
void* g_subVtable[16];
int g_subType = 242;
int g_subTypeCalls = 0;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void* g_forcePed = nullptr;
CVector g_force;
int g_forceCalls = 0;
std::vector<uint32> g_assocIds;
bool g_assocNull = false;
struct BlendCall {
    void* clump;
    int32 group, anim;
    float delta;
};
std::vector<BlendCall> g_blends;
void* g_clearIntel = nullptr;
bool g_clearA = true, g_clearB = false;
int g_clearCalls = 0;
int32 g_deadTime = -1;
bool g_deadFlag = true;
int g_deadCalls = 0;
struct DieCall {
    int32 weapon, group, anim, dir;
    float blend, speed;
    bool stealth, falling, overRailing;
};
std::vector<DieCall> g_dies;
struct LosCall {
    CVector from, to;
    bool flags[7];
};
std::vector<LosCall> g_los;
std::vector<bool> g_losResults;
std::size_t g_losPos = 0;

void ResetFakes() {
    g_subType = 242;
    g_subTypeCalls = 0;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_forcePed = nullptr;
    g_force = CVector();
    g_forceCalls = 0;
    g_assocIds.clear();
    g_assocNull = false;
    g_blends.clear();
    g_clearIntel = nullptr;
    g_clearCalls = 0;
    g_deadCalls = 0;
    g_dies.clear();
    g_los.clear();
    g_losResults.clear();
    g_losPos = 0;
    for (Raw* r : {&g_ped, &g_sub, &g_matrix, &g_assoc, &g_entity})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    // Matrix: right (1,0,0) at +0x00, up (0,1,0) at +0x10,
    // position (10,20,30) at +0x30.
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x30, 10.0f);
    Put<float>(g_matrix.b, 0x34, 20.0f);
    Put<float>(g_matrix.b, 0x38, 30.0f);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x20,
               reinterpret_cast<void*>(std::size_t(0xC10C)));
    Put<void*>(g_ped.b, 0x538,
               reinterpret_cast<void*>(std::size_t(0x1A7E1)));
    Put<float>(g_assoc.b, 0x34, 1.0f);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexFallToDeath;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
uint8 FlagsOf(const Task* task) { return Get<uint8>(task, 0x2D); }
void SetFlags(Task* task, uint8 flags) {
    Put<uint8>(task, 0x2D, flags);
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
void CheckInAir(CTask* sub) {
    assert(sub != nullptr);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10))); // weak vt
    assert(Get<uint8>(sub, 0x11) == 0xAB); // untouched (quirk)
    assert(Get<uint64>(sub, 0x28) == 0);
    assert(Get<int32>(sub, 0x30) == 0);
    assert(Get<uint8>(sub, 0x31) == 0);
    assert(Get<uint8>(sub, 0x34) == 0xAA); // (0xAB & 0xF8) | 2
    assert(Get<uint8>(sub, 0x35) == 0xAB); // untouched
    assert(Get<int32>(sub, 0x38) == 0);
    assert(Get<int32>(sub, 0x3C) == 123456); // CTimer stub below
    assert(Get<int32>(sub, 0x40) == 500);
    assert(Get<uint8>(sub, 0x44) == 1);
    assert(Get<uint8>(sub, 0x45) == 0);
    assert(Get<uint8>(sub, 0x46) == 0xAB); // untouched
    assert(Get<uint64>(sub, 0x48) == 0);
}
void CheckLand(CTask* sub, int32 animID, uint8 bits) {
    assert(sub != nullptr);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10))); // weak vt
    assert(Get<uint64>(sub, 0x10) == 0);
    assert(Get<int32>(sub, 0x18) == animID);
    assert(Get<uint8>(sub, 0x1C) == (0xA8 | bits));
    assert(Get<uint8>(sub, 0x1D) == 0xAB); // untouched (quirk)
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubApplyMoveForce(void* ped,
                                              CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubApplyMoveForce(void* ped,
                                              CVector force) {
    ++g_forceCalls;
    g_forcePed = ped;
    g_force = force;
}
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id) {
    g_assocIds.push_back(id);
    return g_assocNull ? nullptr : static_cast<void*>(g_assoc.b);
}
__attribute__((weak)) void StubBlend(void* clump, int32 group,
                                     int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void StubBlend(void* clump, int32 group,
                                     int32 anim, float delta) {
    g_blends.push_back({clump, group, anim, delta});
}
__attribute__((weak)) void StubClearTasks(void* intel, bool a,
                                          bool b)
    asm("_ZN16CPedIntelligence10ClearTasksEbb");
__attribute__((weak)) void StubClearTasks(void* intel, bool a,
                                          bool b) {
    ++g_clearCalls;
    g_clearIntel = intel;
    g_clearA = a;
    g_clearB = b;
}
__attribute__((weak)) bool StubLos(const CVector& from,
                                   const CVector& to, bool a,
                                   bool b, bool c, bool d, bool e,
                                   bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool StubLos(const CVector& from,
                                   const CVector& to, bool a,
                                   bool b, bool c, bool d, bool e,
                                   bool f, bool g) {
    LosCall call;
    call.from = from;
    call.to = to;
    call.flags[0] = a;
    call.flags[1] = b;
    call.flags[2] = c;
    call.flags[3] = d;
    call.flags[4] = e;
    call.flags[5] = f;
    call.flags[6] = g;
    g_los.push_back(call);
    assert(g_losPos < g_losResults.size());
    return g_losResults[g_losPos++];
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubSimpleDeadCtor(void*, int32 time, bool flag)
    asm("_ZN15CTaskSimpleDeadC1Eib");
void StubSimpleDeadCtor(void*, int32 time, bool flag) {
    ++g_deadCalls;
    g_deadTime = time;
    g_deadFlag = flag;
}
void StubComplexDieCtor(void*, int32 weapon, int32 group,
                        int32 anim, float blend, float speed,
                        bool stealth, bool falling, int32 dir,
                        bool overRailing)
    asm("_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib");
void StubComplexDieCtor(void*, int32 weapon, int32 group,
                        int32 anim, float blend, float speed,
                        bool stealth, bool falling, int32 dir,
                        bool overRailing) {
    g_dies.push_back({weapon, group, anim, dir, blend, speed,
                      stealth, falling, overRailing});
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Statics (TERAMATI .data values).
    assert(Task::ms_NearEdgeDist == 1.5f);
    assert(Task::ms_FallVerticalDistance == 4.0f);
    assert(Task::ms_PedChestHeightOffset == 0.375f);
    assert(Task::ms_PedShinHeightOffset == 0.5f);
    assert(Task::ms_NoRailingVerticalForce == 4.5f);
    assert(Task::ms_OverRailingVerticalForce == 9.0f);
    assert(Task::ms_LateralForceMagnitude == 6.0f);

    // Ctor / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = new Task(0x103, CVector(1, 2, 3), true, false);
        assert(task->GetTaskType() == 277);
        assert(task->m_NudgeDir == 3); // int truncated to uint8
        CheckVec(task->m_NudgeVec, 1, 2, 3);
        assert(task->m_KnockedBackAnimID == -1);
        assert(task->m_DeathAnimID == -1);
        // Bits 5..7 keep the poisoned allocation (0xAB & 0xE0).
        assert(FlagsOf(task) == (0xA0 | 0x08));
        assert(task->m_bFallingOverRailing &&
               !task->m_bTumbleWhilstFalling);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_NudgeDir == 3);
        CheckVec(clone->m_NudgeVec, 1, 2, 3);
        assert(clone->m_KnockedBackAnimID == -1); // not copied
        assert(FlagsOf(clone) == (0xA0 | 0x08));
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x30 && g_allocSizes[1] == 0x30);
        delete clone;
        delete task;
    }

    // MakeAbortable.
    ResetFakes();
    {
        Task* task = new Task(0, CVector(), false, false);
        for (int32 priority : {0, 1, 3, -1}) {
            assert(!task->MakeAbortable(Ped(), priority, nullptr));
        }
        assert(g_assocIds.empty());
        // Priority 2 with no anims yet: true, no lookups.
        assert(task->MakeAbortable(Ped(), 2, nullptr));
        assert(g_assocIds.empty());
        task->m_KnockedBackAnimID = static_cast<AnimationId>(26);
        task->m_DeathAnimID = static_cast<AnimationId>(24);
        assert(task->MakeAbortable(Ped(), 2, nullptr));
        assert(g_assocIds.size() == 2 && g_assocIds[0] == 26 &&
               g_assocIds[1] == 24);
        assert(Get<float>(g_assoc.b, 0x34) == -1000.0f);
        // Missing associations: still true.
        g_assocNull = true;
        assert(task->MakeAbortable(Ped(), 2, nullptr));
        delete task;
    }

    // CreateFirstSubTask: anim table, force, ped flags, InAir.
    ResetFakes();
    {
        const int32 kAnims[4] = {26, 27, 24, 25};
        for (int32 dir = 0; dir <= 3; ++dir) {
            ResetFakes();
            Put<uint64>(g_ped.b, 0x584, 0xFF);
            Put<uint64>(g_ped.b, 0x58C, 0x1234);
            Task* task =
                new Task(dir, CVector(0.5f, -2, 99), dir == 1, false);
            CTask* sub = task->CreateFirstSubTask(Ped());
            assert(task->m_KnockedBackAnimID == kAnims[dir]);
            assert(g_forceCalls == 1 && g_forcePed == g_ped.b);
            // z of the nudge vector is ignored; vertical force
            // depends on m_bFallingOverRailing.
            CheckVec(g_force, 3.0f, -12.0f, dir == 1 ? 9.0f : 4.5f);
            assert(Get<uint64>(g_ped.b, 0x584) == 0xFE);
            assert(Get<uint64>(g_ped.b, 0x58C) == 0x1234);
            assert(g_allocSizes.back() == 0x50);
            CheckInAir(sub);
            std::free(sub);
            delete task;
        }
        // Out-of-range dir (signed byte < 0): no anim pick, and
        // the blend fallback only fires for anim IDs 0..3.
        ResetFakes();
        Task* task = new Task(200, CVector(), false, false);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(task->m_KnockedBackAnimID == -1);
        assert(g_blends.empty());
        std::free(sub);
        task->m_KnockedBackAnimID = static_cast<AnimationId>(2);
        sub = task->CreateFirstSubTask(Ped());
        assert(g_blends.size() == 1 && g_blends[0].group == 0 &&
               g_blends[0].anim == 2 && g_blends[0].delta == 1000.0f);
        std::free(sub);
        task->m_KnockedBackAnimID = static_cast<AnimationId>(4);
        sub = task->CreateFirstSubTask(Ped());
        assert(g_blends.size() == 1);
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask after InAir (241): Land, impact or not.
    ResetFakes();
    {
        Task* task = new Task(0, CVector(), false, false);
        SetSub(task);
        g_subType = 241;
        Put<float>(g_ped.b, 0x70, 0.1f); // boundary: >= is impact
        CTask* sub = task->CreateNextSubTask(Ped());
        CheckLand(sub, 24, 4);
        assert(FlagsOf(task) & 0x04);
        std::free(sub);
        Put<float>(g_ped.b, 0x70, -0.2f);
        sub = task->CreateNextSubTask(Ped());
        CheckLand(sub, 24, 4);
        std::free(sub);
        Put<float>(g_ped.b, 0x70, 0.05f);
        sub = task->CreateNextSubTask(Ped());
        CheckLand(sub, -1, 6);
        assert(!(FlagsOf(task) & 0x04)); // impact bit cleared
        std::free(sub);
        // Unknown subtask type: nullptr, nothing else happens.
        g_subType = 205;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_clearCalls == 0 && g_deadCalls == 0);
        delete task;
    }

    // CreateNextSubTask after Land (242): re-fall once, else die.
    ResetFakes();
    {
        Task* task = new Task(0, CVector(), false, false);
        SetSub(task);
        g_subType = 242;
        Put<float>(g_ped.b, 0x70, 0.5f); // still falling fast
        CTask* sub = task->CreateNextSubTask(Ped());
        CheckInAir(sub); // entity null: fall again
        assert(FlagsOf(task) & 0x01);
        std::free(sub);
        // ReadyToDie now set: dies even though still fast, and
        // with no impact the death anim is blended.
        task->m_KnockedBackAnimID = static_cast<AnimationId>(26);
        sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x18);
        assert(g_deadCalls == 1 && g_deadTime == 123456 &&
               !g_deadFlag);
        assert(task->m_DeathAnimID == 24);
        assert(g_assocIds.size() == 1 && g_assocIds[0] == 26);
        assert(g_blends.size() == 1 && g_blends[0].anim == 24 &&
               g_blends[0].delta == 8.0f);
        assert(g_clearCalls == 1 &&
               g_clearIntel ==
                   reinterpret_cast<void*>(std::size_t(0x1A7E1)) &&
               !g_clearA && g_clearB);
        std::free(sub);
        delete task;
    }
    ResetFakes();
    {
        Task* task = new Task(0, CVector(), false, false);
        SetSub(task);
        g_subType = 242;
        Put<float>(g_ped.b, 0x70, 0.5f);
        Put<void*>(g_ped.b, 0x6F8, g_entity.b);
        Put<uint8>(g_entity.b, 0x5A, 0x09); // & 7 == 1: re-fall
        CTask* sub = task->CreateNextSubTask(Ped());
        CheckInAir(sub);
        std::free(sub);
        delete task;

        ResetFakes();
        task = new Task(0, CVector(), false, false);
        SetSub(task);
        SetFlags(task, 0x04); // landed with impact
        Put<float>(g_ped.b, 0x70, 0.5f);
        Put<void*>(g_ped.b, 0x6F8, g_entity.b);
        Put<uint8>(g_entity.b, 0x5A, 0x0A); // & 7 == 2: die now
        sub = task->CreateNextSubTask(Ped());
        assert(g_deadCalls == 1);
        // Impact: no kill/blend, death anim stays -1.
        assert(g_assocIds.empty() && g_blends.empty());
        assert(task->m_DeathAnimID == -1);
        assert(g_clearCalls == 1);
        std::free(sub);
        delete task;

        // Slow fall after Land: dies without the re-fall.
        ResetFakes();
        task = new Task(0, CVector(), false, false);
        SetSub(task);
        Put<float>(g_ped.b, 0x70, 0.005f);
        sub = task->CreateNextSubTask(Ped());
        assert(g_deadCalls == 1 && !(FlagsOf(task) & 0x01));
        std::free(sub);
        delete task;
    }

    // ControlSubTask.
    ResetFakes();
    {
        Task* task = new Task(0, CVector(), false, false);
        SetSub(task);
        SetFlags(task, 0);
        // Nothing set: subtask returned, type never queried.
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_subTypeCalls == 0);
        // Ped flag +0x64 bit8: swap in CTaskComplexDie.
        Put<uint32>(g_ped.b, 0x64, 0x100);
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_allocSizes.back() == 0x38);
        assert(g_dies.size() == 1);
        const DieCall& die = g_dies[0];
        assert(die.weapon == 53 && die.group == 0 && die.anim == 140);
        assert(die.blend == 4.0f && die.speed == 1.0f);
        assert(!die.stealth && !die.falling && die.dir == 0 &&
               !die.overRailing);
        assert(FlagsOf(task) & 0x02); // m_bDying
        assert(Get<uint64>(g_ped.b, 0x584) == (uint64(1) << 47));
        std::free(sub);
        // Already dying: no second Die task.
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_dies.size() == 1);
        delete task;
    }
    ResetFakes();
    {
        Task* task = new Task(0, CVector(), false, false);
        SetSub(task);
        SetFlags(task, 0x01); // ReadyToDie, not Dying
        g_subType = 218;
        Put<float>(g_ped.b, 0x70, 0.0f);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        g_subType = 242;
        Put<float>(g_ped.b, 0x70, 0.5f); // still falling
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        // Settled: force Land with impact, kill both anims.
        Put<float>(g_ped.b, 0x70, 0.005f);
        task->m_KnockedBackAnimID = static_cast<AnimationId>(26);
        task->m_DeathAnimID = static_cast<AnimationId>(24);
        CTask* sub = task->ControlSubTask(Ped());
        CheckLand(sub, 24, 4);
        assert((FlagsOf(task) & 0x07) == 0x07);
        assert(g_assocIds.size() == 2 && g_assocIds[0] == 26 &&
               g_assocIds[1] == 24);
        std::free(sub);
        delete task;
    }

    // CalcFall.
    ResetFakes();
    {
        int32 dir = 99;
        bool overRailing = true;
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(!Task::CalcFall(Ped(), dir, overRailing));
        assert(dir == 99 && overRailing && g_los.empty());
        Put<uint8>(g_ped.b, 0x585, 0);
        Put<uint8>(g_ped.b, 0x65, 1);
        assert(!Task::CalcFall(Ped(), dir, overRailing));
        assert(dir == 99 && g_los.empty());
        Put<uint8>(g_ped.b, 0x65, 0);

        // Expected shuffle for a fixed seed, replicating the
        // 8 rand() swaps to pin count and order.
        auto expectedDirs = [] {
            std::srand(42);
            int32 dirs[4] = {0, 1, 2, 3};
            for (int i = 0; i < 8; ++i) {
                const int a = std::rand() & 3;
                const int b = std::rand() & 3;
                std::swap(dirs[a], dirs[b]);
            }
            return std::vector<int32>(dirs, dirs + 4);
        };
        const std::vector<int32> dirs = expectedDirs();
        auto dirVec = [](int32 d) {
            // Matrix axes set in ResetFakes.
            switch (d) {
            case 0: return CVector(0, 1, 0);
            case 1: return CVector(-1, 0, 0);
            case 2: return CVector(0, -1, 0);
            default: return CVector(1, 0, 0);
            }
        };

        // First direction works; shin check blocked = railing.
        g_losResults = {true, true, false};
        std::srand(42);
        dir = 99;
        overRailing = false;
        assert(Task::CalcFall(Ped(), dir, overRailing));
        assert(dir == dirs[0] && overRailing);
        assert(g_los.size() == 3);
        const CVector v = dirVec(dir);
        const CVector edge(v.x * 1.5f + 10, v.y * 1.5f + 20,
                           v.z * 1.5f + 30.375f);
        CheckVec(g_los[0].from, edge.x, edge.y, edge.z);
        CheckVec(g_los[0].to, edge.x, edge.y, edge.z - 4.0f);
        CheckVec(g_los[1].from, edge.x + v.x * 0.7f,
                 edge.y + v.y * 0.7f, edge.z + v.z * 0.7f);
        CheckVec(g_los[1].to, 10, 20, 30.375f);
        CheckVec(g_los[2].from, 10, 20, 29.5f);
        CheckVec(g_los[2].to, v.x * 1.5f + 10 + v.x * 0.7f,
                 v.y * 1.5f + 20 + v.y * 0.7f,
                 v.z * 1.5f + 29.5f + v.z * 0.7f);
        for (const LosCall& call : g_los) {
            assert(call.flags[0] && call.flags[1] && !call.flags[2] &&
                   call.flags[3] && !call.flags[4] &&
                   !call.flags[5] && !call.flags[6]);
        }

        // Shin check clear: no railing.
        ResetFakes();
        g_losResults = {true, true, true};
        std::srand(42);
        assert(Task::CalcFall(Ped(), dir, overRailing));
        assert(dir == dirs[0] && !overRailing);

        // First direction blocked at the edge, second works.
        ResetFakes();
        g_losResults = {false, true, true, true};
        std::srand(42);
        assert(Task::CalcFall(Ped(), dir, overRailing));
        assert(dir == dirs[1] && g_los.size() == 4);

        // Both directions blocked: false, dir holds the second
        // tried direction, overRailing untouched (quirk).
        ResetFakes();
        g_losResults = {false, false};
        std::srand(42);
        overRailing = true;
        assert(!Task::CalcFall(Ped(), dir, overRailing));
        assert(dir == dirs[1] && overRailing && g_los.size() == 2);

        // Railing back-check fails, then second direction fails.
        ResetFakes();
        g_losResults = {true, false, false};
        std::srand(42);
        assert(!Task::CalcFall(Ped(), dir, overRailing));
        assert(dir == dirs[1] && g_los.size() == 3);
    }

    // Serialize / CreateTask round trip.
    ResetFakes();
    {
        Task* task = new Task(2, CVector(1.5f, -2.5f, 3.5f),
                              true, false);
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 5);
        assert(g_serializeErrors == 0);
        assert(g_save.size() == 4 + 1 + 12 + 1 + 1);
        int32 type;
        std::memcpy(&type, g_save.data(), 4);
        assert(type == 277);
        assert(static_cast<uint8>(g_save[4]) == 2);
        CVector savedVec;
        std::memcpy(&savedVec, g_save.data() + 5, 12);
        CheckVec(savedVec, 1.5f, -2.5f, 3.5f);
        assert(static_cast<uint8>(g_save[17]) == 1);
        assert(static_cast<uint8>(g_save[18]) == 0);
        delete task;

        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<uint8>(3);
        PushLoad(fence);
        PushLoad(CVector(4, 5, 6));
        PushLoad(fence);
        PushLoad<uint8>(2); // nonzero counts as true
        PushLoad(fence);
        PushLoad<uint8>(1);
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_NudgeDir == 3);
        CheckVec(createdTask->m_NudgeVec, 4, 5, 6);
        assert(createdTask->m_bFallingOverRailing &&
               createdTask->m_bTumbleWhilstFalling);
        delete created;
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
