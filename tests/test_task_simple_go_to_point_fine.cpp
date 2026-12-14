// Host tests for CTaskSimpleGoToPointFine
// (source/game/Task/TaskSimpleGoToPointFine.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front), the rest are strong and live
// only here (CTaskSimpleGoTo is not reversed yet; its ctor and
// ms_fTargetRadius also have weak inert stubs in
// collision_stubs.cpp, so the strong definitions here win).
// No libc/libm/std:: stubs. The base-class typeinfo is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleGoToPointFine.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// Event codes for call-order checks.
enum {
    kQuitIK = 1, kSetUpIK, kHasCircled, kSetMoveAnim,
    kSetMoveState, kBlend, kAdd, kDeleteAnim, kSetCurrentTime,
    kGetDuck, kControlDuck,
};
std::vector<int> g_log;
std::vector<int> g_moveStates;
std::vector<void*> g_deletedAnims;
std::vector<void*> g_currentTimeAnims;

Raw g_ped, g_pedMatrix;
void* g_pedVtable[32];
void FakeSetMoveAnim(const void*) { g_log.push_back(kSetMoveAnim); }

Raw g_anims[16];
void* g_animVtable[4];
void FakeAnimDelete(const void* anim) {
    g_log.push_back(kDeleteAnim);
    g_deletedAnims.push_back(const_cast<void*>(anim));
}
void* g_assoc[16]; // by anim id, nullptr = absent
int g_addPool = 8;
int32 g_addGroup = -1, g_addId = -1;
int32 g_blendGroup = -1, g_blendId = -1;
float g_blendDelta = 0;

bool g_circled = false;
float g_angle = 1.0f;
float g_angleArgs[4] = {};
void* g_duckFirst = nullptr;
void* g_duckSecond = nullptr;
int g_duckCalls = 0;
void* g_controlDuckTask = nullptr;
float g_controlDuckVec[2] = {};

int g_goToCtorCalls = 0, g_goToDtorCalls = 0;
int32 g_goToMoveState = -1;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleGoToPointFine;

void SetupPed(CVector pos, bool withMatrix = true) {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_pedMatrix.b, 0, sizeof(g_pedMatrix.b));
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_ped.b, 0x20, g_ped.b); // clump (opaque)
    Put<void*>(g_ped.b, 0x538, g_ped.b); // intelligence (opaque)
    Put<int32>(g_ped.b, 0x630, 77);     // motion anim group
    Put<int32>(g_ped.b, 0x6A4, -9);     // move-state-anim
    if (withMatrix) {
        Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
        Put<CVector>(g_pedMatrix.b, 0x30, pos);
    } else {
        Put<CVector>(g_ped.b, 0x08, pos);
    }
}

void ResetFakes() {
    g_log.clear();
    g_moveStates.clear();
    g_deletedAnims.clear();
    g_currentTimeAnims.clear();
    for (auto& a : g_assoc) a = nullptr;
    for (auto& anim : g_anims) {
        std::memset(anim.b, 0, sizeof(anim.b));
        Put<void*>(anim.b, 0, g_animVtable);
        Put<float>(anim.b, 0x30, -5.0f);
        Put<float>(anim.b, 0x34, -5.0f);
        Put<float>(anim.b, 0x3C, -5.0f);
        Put<uint16>(anim.b, 0x46, 0x10);
    }
    g_addPool = 8;
    g_circled = false;
    g_duckFirst = g_duckSecond = nullptr;
    g_duckCalls = 0;
    g_controlDuckTask = nullptr;
    SetupPed(CVector(0, 0, 0));
}
void* Assoc(int id) {
    g_assoc[id] = g_anims[id].b;
    return g_assoc[id];
}
bool Deleted(void* anim) {
    for (void* d : g_deletedAnims)
        if (d == anim) return true;
    return false;
}

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    g_log.push_back(kSetMoveState);
    g_moveStates.push_back(state);
}
__attribute__((weak)) float StubGetAngle(float x1, float y1,
                                         float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubGetAngle(float x1, float y1,
                                         float x2, float y2) {
    g_angleArgs[0] = x1; g_angleArgs[1] = y1;
    g_angleArgs[2] = x2; g_angleArgs[3] = y2;
    return g_angle;
}
__attribute__((weak)) float StubLimitAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitAngle(float angle) {
    return angle + 0.25f;
}
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id) {
    return id < 16 ? g_assoc[id] : nullptr;
}
__attribute__((weak)) void* StubGetTaskDuck(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
__attribute__((weak)) void* StubGetTaskDuck(const void*, bool) {
    g_log.push_back(kGetDuck);
    return ++g_duckCalls == 1 ? g_duckFirst : g_duckSecond;
}
struct Vec2 { float x, y; };
__attribute__((weak)) bool StubControlDuckMove(void* task, Vec2 v)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
__attribute__((weak)) bool StubControlDuckMove(void* task, Vec2 v) {
    g_log.push_back(kControlDuck);
    g_controlDuckTask = task;
    g_controlDuckVec[0] = v.x;
    g_controlDuckVec[1] = v.y;
    return true;
}
__attribute__((weak)) void StubSetCurrentTime(void* anim, float t)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetCurrentTime(void* anim, float) {
    g_log.push_back(kSetCurrentTime);
    g_currentTimeAnims.push_back(anim);
}
__attribute__((weak)) void* StubBlendAnimation(void*, int32 group,
                                               int32 id, float d)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void*, int32 group,
                                               int32 id, float d) {
    g_log.push_back(kBlend);
    g_blendGroup = group; g_blendId = id; g_blendDelta = d;
    return g_anims[15].b;
}
__attribute__((weak)) void* StubAddAnimation(void*, int32 group,
                                             int32 id)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump"
        "12AssocGroupId11AnimationId");
__attribute__((weak)) void* StubAddAnimation(void*, int32 group,
                                             int32 id) {
    g_log.push_back(kAdd);
    g_addGroup = group; g_addId = id;
    void* anim = g_anims[g_addPool++].b;
    g_assoc[id] = anim;
    return anim;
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
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
// Emulates the real base ctor writes (0x631664).
void StubGoToCtor(void* self, int32 moveState,
                  const CVector& target, float radius)
    asm("_ZN15CTaskSimpleGoToC2EiRK7CVectorf");
void StubGoToCtor(void* self, int32 moveState,
                  const CVector& target, float radius) {
    ++g_goToCtorCalls;
    g_goToMoveState = moveState;
    Put<void*>(self, 0x08, nullptr);
    Put<int32>(self, 0x10, moveState);
    Put<CVector>(self, 0x14, target);
    Put<float>(self, 0x20, radius);
    Put<uint8>(self, 0x24,
               static_cast<uint8>(Get<uint8>(self, 0x24) & 0xC0));
}
void StubGoToDtor(void*) asm("_ZN15CTaskSimpleGoToD2Ev");
void StubGoToDtor(void*) { ++g_goToDtorCalls; }
bool StubHasCircled(void*, void*)
    asm("_ZN15CTaskSimpleGoTo16HasCircledTargetEP4CPed");
bool StubHasCircled(void*, void*) {
    g_log.push_back(kHasCircled);
    return g_circled;
}
void StubSetUpIK(void*, void*)
    asm("_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed");
void StubSetUpIK(void*, void*) { g_log.push_back(kSetUpIK); }
void StubQuitIK(void*, void*)
    asm("_ZN15CTaskSimpleGoTo6QuitIKEP4CPed");
void StubQuitIK(void*, void*) { g_log.push_back(kQuitIK); }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

} // namespace

char goToTypeInfo[32] asm("_ZTI15CTaskSimpleGoTo");
float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") = 0.5f;

int main() {
    for (auto& slot : g_pedVtable) slot = nullptr;
    g_pedVtable[24] = reinterpret_cast<void*>(&FakeSetMoveAnim);
    for (auto& slot : g_animVtable) slot = nullptr;
    g_animVtable[1] = reinterpret_cast<void*>(&FakeAnimDelete);

    // Ctor / type / Clone quirks.
    ResetFakes();
    {
        Task* task = new Task(1.5f, CVector(3, 4, 5), 0.25f,
                              reinterpret_cast<CEntity*>(g_ped.b));
        assert(task->GetTaskType() == 926);
        assert(g_goToMoveState == 4);
        assert(task->m_nMoveState == 4);
        assert(Near(task->m_vecTarget.x, 3) &&
               Near(task->m_vecTarget.y, 4) &&
               Near(task->m_vecTarget.z, 5));
        assert(Near(task->m_fRadius, 0.25f));
        assert(Near(task->m_fMoveRatio, 1.5f));
        assert(task->m_nFlags == 0x80); // poison 0xAB & 0xC0
        task->m_nMoveState = 7;
        task->m_nFlags = 0xFF;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task);
        assert(clone->m_nMoveState == 4);   // forced, not copied
        assert(clone->m_nFlags == 0x80);    // not copied
        assert(Near(clone->m_fMoveRatio, 1.5f));
        assert(Near(clone->m_vecTarget.z, 5));
        assert(Near(clone->m_fRadius, 0.25f));
        delete clone;
        delete task;
        assert(g_goToDtorCalls == 2 && g_deleteCalls == 2);
    }

    // BaseRatio / SetMoveRatio / SetTargetPos.
    assert(Near(Task::BaseRatio(static_cast<eMoveState>(4)), 1));
    assert(Near(Task::BaseRatio(static_cast<eMoveState>(5)), 0));
    assert(Near(Task::BaseRatio(static_cast<eMoveState>(6)), 2));
    assert(Near(Task::BaseRatio(static_cast<eMoveState>(7)), 3));
    assert(Near(Task::BaseRatio(static_cast<eMoveState>(0)), 0));
    assert(Near(Task::BaseRatio(static_cast<eMoveState>(99)), 0));
    {
        Task task(0.0f, CVector(1, 2, 3), 0.5f, nullptr);
        task.SetMoveRatio(2.25f);
        assert(Near(task.m_fMoveRatio, 2.25f));
        task.m_nFlags = 0xFF;
        task.SetTargetPos(CVector(1, 2, 3)); // no-op: same+radius
        assert(task.m_nFlags == 0xFF);
        task.SetTargetPos(CVector(4, 5, 6));
        assert(Near(task.m_vecTarget.x, 4));
        assert(Near(task.m_fRadius, 0.5f));
        assert(task.m_nFlags == 0xF0); // (0xFF & 0xD0) | 0x20
        task.m_fRadius = 9.0f;
        task.SetTargetPos(CVector(4, 5, 6)); // radius differs
        assert(Near(task.m_fRadius, 0.5f));
    }

    // MakeAbortable / Finish call order.
    ResetFakes();
    {
        Task task(1.0f, CVector(0, 0, 0), 0.5f, nullptr);
        task.m_nMoveState = 6;
        assert(task.MakeAbortable(Ped(), 99, nullptr));
        assert((g_log == std::vector<int>{kQuitIK, kSetMoveState,
                                          kSetMoveAnim,
                                          kSetMoveState,
                                          kSetMoveAnim}));
        assert((g_moveStates == std::vector<int>{1, 6}));
        g_log.clear();
        g_moveStates.clear();
        task.Finish(Ped());
        assert((g_log == std::vector<int>{kSetMoveState,
                                          kSetMoveAnim,
                                          kSetMoveState,
                                          kSetMoveAnim}));
        assert((g_moveStates == std::vector<int>{1, 6}));
    }

    // ProcessPed: inside radius finishes, no HasCircledTarget.
    ResetFakes();
    {
        Task task(1.0f, CVector(0.3f, 0.4f, 99), 0.5f, nullptr);
        assert(task.ProcessPed(Ped())); // dist 0.5, z ignored
        assert(g_log.front() == kQuitIK);
        for (int e : g_log) assert(e != kHasCircled);
    }
    // Outside radius but circled: finishes.
    ResetFakes();
    g_circled = true;
    {
        Task task(1.0f, CVector(10, 0, 0), 0.5f, nullptr);
        assert(task.ProcessPed(Ped()));
        assert(g_log[0] == kHasCircled && g_log[1] == kQuitIK);
    }
    // Outside, not circled: blended anim, heading, SetUpIK.
    ResetFakes();
    Assoc(0);
    {
        Task task(0.5f, CVector(3, 4, 0), 0.5f, nullptr);
        assert(!task.ProcessPed(Ped()));
        assert(Near(g_angleArgs[0], 3) && Near(g_angleArgs[1], 4));
        assert(Near(g_angleArgs[2], 0) && Near(g_angleArgs[3], 0));
        assert(Near(Get<float>(g_ped.b, 0x6C8), 1.25f));
        assert(g_log.back() == kSetUpIK);
        assert(task.m_nMoveState == 4);
    }
    // No-matrix ped position path.
    ResetFakes();
    SetupPed(CVector(3, 4, 0), false);
    {
        Task task(0.5f, CVector(3, 4, 0), 0.5f, nullptr);
        assert(task.ProcessPed(Ped()));
    }

    // SetBlendedMoveAnim ratio 0: blend idle, delete move anims.
    ResetFakes();
    Assoc(0); Assoc(1); Assoc(2);
    {
        Task task(0.0f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        assert(g_blendGroup == 77 && g_blendId == 3);
        assert(Near(g_blendDelta, 4.0f));
        assert(Deleted(g_anims[0].b) && Deleted(g_anims[1].b) &&
               Deleted(g_anims[2].b));
        assert((g_moveStates == std::vector<int>{1}));
        assert(task.m_nMoveState == 1);
        assert(Get<int32>(g_ped.b, 0x6A4) == -9); // untouched
    }
    // Ratio 0 with idle present: no BlendAnimation.
    ResetFakes();
    Assoc(3);
    {
        Task task(0.0f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        for (int e : g_log) assert(e != kBlend);
        assert(!Deleted(g_anims[3].b));
    }
    // Ratio 0.5: fixed walk blend 1, idle/anim10 deleted.
    ResetFakes();
    Assoc(0); Assoc(1); Assoc(2); Assoc(3); Assoc(10);
    {
        Task task(0.5f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        assert(Near(Get<float>(g_anims[0].b, 0x30), 1.0f));
        assert(Near(Get<float>(g_anims[0].b, 0x34), 0.0f));
        assert(Get<uint16>(g_anims[0].b, 0x46) == 0x11);
        assert(Deleted(g_anims[1].b) && Deleted(g_anims[2].b));
        assert(Deleted(g_anims[3].b) && Deleted(g_anims[10].b));
        assert(Near(Get<float>(g_anims[10].b, 0x34), -1.0f));
        assert(g_currentTimeAnims.size() == 2); // walk + run
        assert(task.m_nMoveState == 4);
        assert(Get<int32>(g_ped.b, 0x6A4) == 4);
    }
    // Ratio 1.5 with AddAnimation for missing walk/run.
    ResetFakes();
    Assoc(2);
    {
        Task task(1.5f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        void* walk = g_assoc[0];
        void* run = g_assoc[1];
        assert(walk && run && walk != run);
        assert(Near(Get<float>(walk, 0x30), 0.5f));
        assert(Near(Get<float>(run, 0x30), 0.5f));
        assert(Near(Get<float>(walk, 0x3C), 1.0f)); // speed set
        assert(Deleted(g_anims[2].b));
        assert(task.m_nMoveState == 6);
        assert(Get<int32>(g_ped.b, 0x6A4) == 6);
    }
    // Ratio 2.5: walk deleted, run/sprint blended.
    ResetFakes();
    Assoc(0); Assoc(1); Assoc(2);
    {
        Task task(2.5f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        assert(Deleted(g_anims[0].b));
        assert(Near(Get<float>(g_anims[1].b, 0x30), 0.5f));
        assert(Near(Get<float>(g_anims[2].b, 0x30), 0.5f));
        assert(task.m_nMoveState == 7);
    }
    // Ratio > 3: idle handling still runs, no move-state update.
    ResetFakes();
    Assoc(3);
    {
        Task task(3.5f, CVector(0, 0, 0), 0.5f, nullptr);
        task.m_nMoveState = 4;
        task.SetBlendedMoveAnim(Ped());
        assert(Deleted(g_anims[3].b));
        assert(g_moveStates.empty());
        assert(task.m_nMoveState == 4);
        assert(Get<int32>(g_ped.b, 0x6A4) == -9);
    }
    // Negative ratio takes the walk branch.
    ResetFakes();
    Assoc(0);
    {
        Task task(-1.0f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        assert(task.m_nMoveState == 4);
        assert(Near(Get<float>(g_anims[0].b, 0x30), 1.0f));
    }
    // Ducking: second GetTaskDuck result drives ControlDuckMove.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 26);
    g_duckFirst = g_anims[4].b;
    g_duckSecond = g_anims[5].b;
    {
        Task task(3.0f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        assert(g_duckCalls == 2);
        assert(g_controlDuckTask == g_anims[5].b);
        assert(Near(g_controlDuckVec[0], 0.0f));
        assert(Near(g_controlDuckVec[1], -1.0f)); // clamped
        assert(g_moveStates.empty());
    }
    // Ducking flag but no duck task: falls through to ratio path.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 26);
    Assoc(0);
    {
        Task task(0.5f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        assert(g_duckCalls == 1);
        assert(task.m_nMoveState == 4);
    }
    // bResetWalkAnims: times reset, bit cleared.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 32);
    Assoc(0); Assoc(1); Assoc(2);
    {
        Task task(0.5f, CVector(0, 0, 0), 0.5f, nullptr);
        task.SetBlendedMoveAnim(Ped());
        assert(g_currentTimeAnims.size() == 3);
        assert(Get<uint64>(g_ped.b, 0x584) == 0);
    }

    std::printf("test_task_simple_go_to_point_fine OK\n");
    return 0;
}
