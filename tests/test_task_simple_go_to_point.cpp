// Host tests for CTaskSimpleGoToPoint
// (source/game/Task/TaskSimpleGoToPoint.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front, out-of-line), the rest are strong
// and live only here (CTaskSimpleGoTo is not reversed yet; its
// ctor/dtor/SetUpIK also have weak inert stubs in
// collision_stubs.cpp, so the strong definitions here win).
// No libc/libm/std:: stubs. The base-class typeinfo is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly, not
// device behaviour. The vptr is never asserted.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleGoToPoint.h"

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

enum {
    kSetUpIK = 1, kIsLooking, kAbortLook, kStandCtor,
    kStandProcess, kStandDtor, kScan, kGetDuck, kControlDuck,
    kSetMoveState, kSetMoveAnim, kBlendRatio, kRealAnim,
    kGetHold, kCantSprint, kGetAnim, kSprint,
};
std::vector<int> g_log;
std::vector<int> g_moveStates;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_goToDtorCalls = 0;

Raw g_ped, g_matrix, g_intel, g_pad, g_weaponInfo, g_extra;
Raw g_anims[4];
void* g_pedVtable[32];
void FakeSetMoveAnim(const void*) { g_log.push_back(kSetMoveAnim); }

bool g_isLooking = false, g_isPlayer = false;
bool g_cantSprint = true;
float g_sprint = 0.0f;
void* g_duckFirst = nullptr;
void* g_duckSecond = nullptr;
int g_duckCalls = 0;
void* g_controlDuckTask = nullptr;
float g_controlDuckVec[2] = {};
void* g_holdFirst = nullptr;
void* g_holdSecond = nullptr;
int g_holdCalls = 0;
int g_scanType = -1;
void* g_scanThis = nullptr;
void* g_blendTarget = reinterpret_cast<void*>(std::size_t(1));
float g_angleArgs[4] = {};
int g_angleCalls = 0;
int32 g_standDuration = -1;
bool g_standForever = true, g_standTill = true;
float g_standDelta = 0;
int32 g_weaponType = -1;
int g_weaponSkill = -1;
std::vector<uint32> g_animIds;

extern float& TimeStep() {
    extern float ms_fTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
    return ms_fTimeStep;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleGoToPoint;

void SetupPed(CVector pos) {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_pad.b, 0, sizeof(g_pad.b));
    std::memset(g_weaponInfo.b, 0, sizeof(g_weaponInfo.b));
    std::memset(g_extra.b, 0, sizeof(g_extra.b));
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, pos);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x540, g_extra.b);
    Put<int32>(g_ped.b, 0x630, 3); // anim group
}
void ResetFakes() {
    g_log.clear();
    g_moveStates.clear();
    g_animIds.clear();
    g_isLooking = g_isPlayer = false;
    g_cantSprint = true;
    g_sprint = 0.0f;
    g_duckFirst = g_duckSecond = nullptr;
    g_duckCalls = 0;
    g_holdFirst = g_holdSecond = nullptr;
    g_holdCalls = 0;
    g_scanType = -1;
    g_scanThis = nullptr;
    g_blendTarget = reinterpret_cast<void*>(std::size_t(1));
    g_angleCalls = 0;
    TimeStep() = 1.0f;
    for (auto& a : g_anims) std::memset(a.b, 0, sizeof(a.b));
    SetupPed(CVector(0, 0, 0));
}
bool Logged(int code) {
    for (int c : g_log)
        if (c == code) return true;
    return false;
}

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) bool StubIsLooking(void*, void*) {
    g_log.push_back(kIsLooking);
    return g_isLooking;
}
__attribute__((weak)) void StubAbortLook(void*, void*, int32)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLook(void*, void*, int32 t) {
    assert(t == 250);
    g_log.push_back(kAbortLook);
}
__attribute__((weak)) void StubStandCtor(void*, int32 d, bool f,
                                         bool t, float delta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandCtor(void*, int32 d, bool f,
                                         bool t, float delta) {
    g_log.push_back(kStandCtor);
    g_standDuration = d;
    g_standForever = f;
    g_standTill = t;
    g_standDelta = delta;
}
__attribute__((weak)) bool StubStandProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
__attribute__((weak)) bool StubStandProcess(void*, void*) {
    g_log.push_back(kStandProcess);
    return true;
}
__attribute__((weak)) void StubStandDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
__attribute__((weak)) void StubStandDtor(void*) {
    g_log.push_back(kStandDtor);
}
__attribute__((weak)) void* StubGetDuck(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
__attribute__((weak)) void* StubGetDuck(const void*, bool) {
    g_log.push_back(kGetDuck);
    return ++g_duckCalls == 1 ? g_duckFirst : g_duckSecond;
}
struct Vec2 { float x, y; };
__attribute__((weak)) bool StubControlDuck(void* task, Vec2 v)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
__attribute__((weak)) bool StubControlDuck(void* task, Vec2 v) {
    g_log.push_back(kControlDuck);
    g_controlDuckTask = task;
    g_controlDuckVec[0] = v.x;
    g_controlDuckVec[1] = v.y;
    return true;
}
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    g_log.push_back(kSetMoveState);
    g_moveStates.push_back(state);
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubGetPad(int32)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32) { return g_pad.b; }
__attribute__((weak)) void* StubGetHold(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
__attribute__((weak)) void* StubGetHold(const void*, bool) {
    g_log.push_back(kGetHold);
    return ++g_holdCalls == 1 ? g_holdFirst : g_holdSecond;
}
__attribute__((weak)) bool StubCantSprint(void*, uint32)
    asm("_ZN14SurfaceInfos_c12CantSprintOnEj");
__attribute__((weak)) bool StubCantSprint(void*, uint32) {
    g_log.push_back(kCantSprint);
    return g_cantSprint;
}
__attribute__((weak)) void StubBlendRatio(void*, void* target)
    asm("_ZN10CPlayerPed23SetPlayerMoveBlendRatioEP7CVector");
__attribute__((weak)) void StubBlendRatio(void*, void* target) {
    g_log.push_back(kBlendRatio);
    g_blendTarget = target;
}
__attribute__((weak)) void StubRealAnim(void*)
    asm("_ZN10CPlayerPed15SetRealMoveAnimEv");
__attribute__((weak)) void StubRealAnim(void*) {
    g_log.push_back(kRealAnim);
}
__attribute__((weak)) float StubGetAngle(float x1, float y1,
                                         float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubGetAngle(float x1, float y1,
                                         float x2, float y2) {
    ++g_angleCalls;
    g_angleArgs[0] = x1; g_angleArgs[1] = y1;
    g_angleArgs[2] = x2; g_angleArgs[3] = y2;
    return 1.0f;
}
__attribute__((weak)) float StubLimitAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitAngle(float angle) {
    return angle + 0.25f;
}
__attribute__((weak)) void* StubGetAnim(void*, uint32 id)
    asm("_ZN20CAnimBlendAssocGroup12GetAnimationEj");
__attribute__((weak)) void* StubGetAnim(void*, uint32 id) {
    g_log.push_back(kGetAnim);
    g_animIds.push_back(id);
    return g_anims[id].b;
}
__attribute__((weak)) float StubSprint(void*, int32)
    asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");
__attribute__((weak)) float StubSprint(void*, int32) {
    g_log.push_back(kSprint);
    return g_sprint;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (not yet reversed / base) ---------------------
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
    Put<void*>(self, 0x08, nullptr);
    Put<int32>(self, 0x10, moveState);
    Put<CVector>(self, 0x14, target);
    Put<float>(self, 0x20, radius);
    Put<uint8>(self, 0x24,
               static_cast<uint8>(Get<uint8>(self, 0x24) & 0xC0));
}
void StubGoToDtor(void*) asm("_ZN15CTaskSimpleGoToD2Ev");
void StubGoToDtor(void*) { ++g_goToDtorCalls; }
void StubSetUpIK(void*, void*)
    asm("_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed");
void StubSetUpIK(void*, void*) { g_log.push_back(kSetUpIK); }
void StubScan(void* scanner, void*, int32 type)
    asm("_ZN13CEventScanner16ScanForEventsNowERK4CPedi");
void StubScan(void* scanner, void*, int32 type) {
    g_log.push_back(kScan);
    g_scanThis = scanner;
    g_scanType = type;
}
void* StubWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubWeaponInfo(int32 type, int8 skill) {
    g_weaponType = type;
    g_weaponSkill = skill;
    return g_weaponInfo.b;
}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
} // extern "C"

} // namespace

char goToTypeInfo[32] asm("_ZTI15CTaskSimpleGoTo");
__attribute__((weak)) alignas(16) char ikChainMan[0x100]
    asm("g_ikChainMan");
__attribute__((weak)) alignas(16) char surfaceInfos[0x100]
    asm("g_surfaceInfos");
__attribute__((weak)) float timeStep
    asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
__attribute__((weak)) alignas(16) char animAssocGroups[0x1000]
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");

int main() {
    for (auto& slot : g_pedVtable) slot = nullptr;
    g_pedVtable[24] = reinterpret_cast<void*>(&FakeSetMoveAnim);

    // Ctor / type / Clone quirks.
    ResetFakes();
    {
        Task* task = new Task(6, CVector(3, 4, 5), 0.25f,
                              true, false);
        assert(g_allocSizes.back() == 0x38);
        assert(task->GetTaskType() == 900);
        assert(task->m_nMoveState == 6);
        assert(Near(task->m_vecTarget.x, 3) &&
               Near(task->m_vecTarget.z, 5));
        assert(Near(task->m_fRadius, 0.25f));
        assert(task->m_nFlags == 0x80);  // poison 0xAB & 0xC0
        assert(task->Flags2() == 0xA1);  // (0xAB & 0xE0) | bit0
        // m_aPrevPos untouched by the ctor (poison survives).
        assert(Get<uint32>(task, 0x28) == 0xABABABAB);
        task->m_nFlags = 0xFF;
        task->Flags2() = 0xFF;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task);
        assert(clone->m_nMoveState == 6);
        assert(clone->m_nFlags == 0x80);   // not copied
        assert(clone->Flags2() == 0xA9);   // bits 0+3 only
        assert(Near(clone->m_vecTarget.y, 4));
        delete clone;
        delete task;
        assert(g_goToDtorCalls == 2 && g_deleteCalls == 2);
    }

    // MakeAbortable priorities + IK quit.
    ResetFakes();
    {
        Task task(4, CVector(0, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(task.Flags2() == 0x02);
        assert(task.MakeAbortable(Ped(), 1, nullptr));
        assert(!Logged(kStandCtor));
        g_log.clear();
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert((g_log == std::vector<int>{kStandCtor,
                                          kStandProcess,
                                          kStandDtor}));
        assert(g_standDuration == 0 && !g_standForever &&
               !g_standTill && Near(g_standDelta, 8.0f));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        task.m_nFlags = 0x10;
        g_isLooking = true;
        g_log.clear();
        assert(task.MakeAbortable(Ped(), 1, nullptr));
        assert((g_log == std::vector<int>{kIsLooking,
                                          kAbortLook}));
        assert(task.m_nFlags == 0x10); // bit not cleared
    }

    // Normal NPC walk: heading, SetUpIK, prev pos, ped flag.
    ResetFakes();
    {
        Task task(6, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        assert(!task.ProcessPed(Ped()));
        assert((g_moveStates == std::vector<int>{6}));
        assert(Logged(kSetMoveAnim) && Logged(kSetUpIK));
        assert(Near(g_angleArgs[0], 1) && Near(g_angleArgs[1], 0));
        assert(Near(Get<float>(g_ped.b, 0x6C8), 1.25f));
        assert(Near(task.m_aPrevPos[0], 0));
        assert(Get<int32>(g_ped.b, 0x698) & 0x08);
        assert(task.m_nFlags & 0x01); // ped left of target
    }

    // Circled finish (preset quadrant bits) + latch + IK quit;
    // flag2 bit4 blocks it and is cleared by the SetUpIK tail.
    ResetFakes();
    {
        Task task(4, CVector(0, 0, 0), 0.5f, false, false);
        task.m_nFlags = 0x1F;
        task.Flags2() = 0;
        g_isLooking = true;
        assert(task.ProcessPed(Ped()));
        assert(task.Flags2() & 0x04);
        assert(Logged(kAbortLook) && !Logged(kSetUpIK));
    }
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.m_nFlags = 0x0F;
        task.Flags2() = 0x10;
        SetupPed(CVector(10, 0, 0));
        assert(!task.ProcessPed(Ped()));
        assert(!(task.Flags2() & 0x10));
        assert(Logged(kSetUpIK));
    }
    // z far blocks circled unless ped byte 0x590 bit6 is set.
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 10), 0.5f, false, false);
        task.m_nFlags = 0x0F;
        task.Flags2() = 0;
        assert(!task.ProcessPed(Ped()));
        assert(Logged(kSetUpIK));
        Put<uint8>(g_ped.b, 0x590, 0x40);
        g_log.clear();
        assert(task.ProcessPed(Ped()));
        assert(task.Flags2() & 0x04);
    }

    // Event scan bits 3 (wins) and 7.
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.m_nFlags = 0x30;
        task.Flags2() = 0x10;
        Put<uint64>(g_ped.b, 0x58C,
                    (uint64(1) << 3) | (uint64(1) << 7));
        g_isLooking = true;
        assert(!task.ProcessPed(Ped()));
        assert(g_scanType == 0);
        assert(g_scanThis == g_intel.b + 0x2D0);
        assert(Get<uint64>(g_ped.b, 0x58C) == (uint64(1) << 7));
        assert(Logged(kAbortLook) && Logged(kSetUpIK));
        assert(!(task.m_nFlags & 0x20));
        assert(!(task.Flags2() & 0x10));
        g_log.clear();
        assert(!task.ProcessPed(Ped()));
        assert(g_scanType == 1);
        assert(Get<uint64>(g_ped.b, 0x58C) == 0);
    }

    // Arrival dot product; overshoot bit skips it.
    ResetFakes();
    {
        SetupPed(CVector(9.8f, 0, 0));
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        task.m_aPrevPos[0] = 11;
        task.m_aPrevPos[1] = 0;
        task.m_aPrevPos[2] = 0;
        assert(task.ProcessPed(Ped()));
        assert(task.Flags2() & 0x04);
        assert(Near(task.m_aPrevPos[0], 9.8f));
    }
    ResetFakes();
    {
        SetupPed(CVector(9.8f, 0, 0));
        // Dot >= 0 but no overshoot bit: still finishes.
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        task.m_aPrevPos[0] = 9;
        task.m_aPrevPos[1] = 0;
        assert(task.ProcessPed(Ped()));
    }
    ResetFakes();
    {
        SetupPed(CVector(9.8f, 0, 0));
        Task task(4, CVector(10, 0, 0), 0.5f, false, true);
        task.Flags2() = 0x08;
        task.m_aPrevPos[0] = 9;
        task.m_aPrevPos[1] = 0;
        assert(!task.ProcessPed(Ped()));
        assert(Logged(kSetUpIK));
    }

    // Velocity prediction finish vs continue.
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        Put<float>(g_ped.b, 0x68, 20.0f); // vel x, step 1
        assert(task.ProcessPed(Ped()));
        assert(task.Flags2() & 0x04);
    }
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        Put<float>(g_ped.b, 0x68, 1.0f);
        assert(!task.ProcessPed(Ped()));
    }

    // Duck: double GetTaskDuck, ratio by move state, no
    // SetMoveState.
    ResetFakes();
    {
        g_duckFirst = g_extra.b;
        g_duckSecond = g_pad.b;
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        assert(!task.ProcessPed(Ped()));
        assert(g_duckCalls == 2);
        assert(g_controlDuckTask == g_pad.b);
        assert(Near(g_controlDuckVec[0], 0) &&
               Near(g_controlDuckVec[1], -0.75f));
        assert(g_moveStates.empty());
    }
    ResetFakes();
    {
        g_duckFirst = g_duckSecond = g_extra.b;
        Task task(6, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        assert(!task.ProcessPed(Ped()));
        assert(Near(g_controlDuckVec[1], -1.1f));
    }

    // Player, pad busy: blend nullptr, no weapon/sprint path.
    ResetFakes();
    {
        g_isPlayer = true;
        Put<uint16>(g_pad.b, 0x110, 1);
        Task task(6, CVector(10, 0, 0), 0.5f, true, false);
        task.Flags2() = 0x01;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendTarget == nullptr);
        assert(Logged(kRealAnim) && !Logged(kCantSprint));
    }
    // Player, flag0: blend from &target; ped state 7 -> 6.
    ResetFakes();
    {
        g_isPlayer = true;
        Put<int8>(g_ped.b, 0x8DC, 1);
        Put<int32>(g_ped.b, 0x750, 42); // weapon type, idx 1
        Put<int32>(g_ped.b, 0x550, 7);
        Task task(6, CVector(10, 0, 0), 0.5f, true, false);
        task.Flags2() = 0x01;
        assert(!task.ProcessPed(Ped()));
        assert(g_weaponType == 42 && g_weaponSkill == 1);
        assert((g_moveStates == std::vector<int>{6, 6}));
        assert(g_blendTarget == &task.m_vecTarget);
    }
    // Player sprint: anim ptrs differ, sprint >= 1 -> state 7,
    // and the state-7-to-6 demotion is skipped.
    ResetFakes();
    {
        g_isPlayer = true;
        g_cantSprint = false;
        g_sprint = 1.5f;
        Put<void*>(g_anims[1].b, 0x18, g_extra.b);
        Put<void*>(g_anims[2].b, 0x18, g_pad.b);
        Put<int32>(g_ped.b, 0x550, 7);
        Task task(6, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        assert(!task.ProcessPed(Ped()));
        assert((g_animIds == std::vector<uint32>{1, 2}));
        assert((g_moveStates == std::vector<int>{6, 7}));
        assert(g_blendTarget == nullptr);
    }
    // Same anim ptr: no sprint query.
    ResetFakes();
    {
        g_isPlayer = true;
        g_cantSprint = false;
        Put<void*>(g_anims[1].b, 0x18, g_extra.b);
        Put<void*>(g_anims[2].b, 0x18, g_extra.b);
        Task task(6, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0;
        assert(!task.ProcessPed(Ped()));
        assert(!Logged(kSprint));
    }

    // Abort pending: finish without heading.
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f, false, false);
        task.Flags2() = 0x02;
        assert(task.ProcessPed(Ped()));
        assert(g_angleCalls == 0);
    }

    // Zero distance + overshoot: heading dir is (1, dy) quirk.
    ResetFakes();
    {
        Task task(4, CVector(0, 0, 0), 0.5f, false, true);
        task.m_nFlags = 0;
        task.Flags2() = 0x08;
        assert(!task.ProcessPed(Ped()));
        assert(Near(g_angleArgs[0], 1) && Near(g_angleArgs[1], 0));
    }

    std::printf("test_task_simple_go_to_point: ok\n");
    return 0;
}
