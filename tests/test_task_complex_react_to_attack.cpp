// Host tests for CTaskComplexReactToAttack
// (source/game/Task/TaskComplexReactToAttack.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here. No
// libc/libm/std::/global new/delete stubs, and no stub for
// this class's vtable/typeinfo; subtask vtables are weak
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
#include <vector>

#include "game/Task/TaskComplexReactToAttack.h"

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

Raw g_ped, g_inflictor, g_pad, g_sub, g_pedMatrix, g_infMatrix;
void* g_subVtable[16];
int g_subTypeCalls = 0, g_subAbortCalls = 0;
bool g_subAbortResult = true;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return 1008;
}
bool FakeSubAbort(void*, void*, int32, const void*) {
    ++g_subAbortCalls;
    return g_subAbortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_isPlayer = false;
int g_isPlayerCalls = 0;
int g_getPadCalls = 0, g_getPadArg = -999;
bool g_getTarget = false;
int g_getTargetCalls = 0;
bool g_getTargetArg = true;
int g_fallCalls = 0;
int32 g_fallArgs[3] = {};
int g_forceCalls = 0;
void* g_forcePed = nullptr;
float g_force[3] = {};

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_isPlayer = false;
    g_isPlayerCalls = 0;
    g_getPadCalls = 0;
    g_getPadArg = -999;
    g_getTarget = false;
    g_getTargetCalls = 0;
    g_getTargetArg = true;
    g_fallCalls = 0;
    g_forceCalls = 0;
    g_forcePed = nullptr;
    g_subTypeCalls = g_subAbortCalls = 0;
    g_subAbortResult = true;
    for (Raw* r : {&g_ped, &g_inflictor, &g_pad, &g_sub,
                   &g_pedMatrix, &g_infMatrix})
        std::memset(r->b, 0, sizeof(r->b));
    Put<float>(g_ped.b, 0x6AC, 100.0f);
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Inflictor() {
    return reinterpret_cast<CEntity*>(g_inflictor.b);
}
using Task = CTaskComplexReactToAttack;
Task* MakeTask(int32 weapon, CEntity* inflictor, float damage,
               int32 dir, int32 zone) {
    return new Task(static_cast<eWeaponType>(weapon), inflictor,
                    damage, dir,
                    static_cast<ePedPieceTypes>(zone));
}
void FreeSub(CTask* task) { std::free(task); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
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
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) void* StubGetPad(int32 pad)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32 pad) {
    ++g_getPadCalls;
    g_getPadArg = pad;
    return g_pad.b;
}
__attribute__((weak)) bool StubGetTarget(void*, bool arg)
    asm("_ZN4CPad9GetTargetEb");
__attribute__((weak)) bool StubGetTarget(void*, bool arg) {
    ++g_getTargetCalls;
    g_getTargetArg = arg;
    return g_getTarget;
}
__attribute__((weak)) void StubApplyMoveForce(void* ped, float x,
                                              float y, float z)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubApplyMoveForce(void* ped, float x,
                                              float y, float z) {
    ++g_forceCalls;
    g_forcePed = ped;
    g_force[0] = x;
    g_force[1] = y;
    g_force[2] = z;
}
__attribute__((weak)) void StubFallCtor(void*, int32 anim,
                                        int32 group,
                                        int32 downTime)
    asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId"
        "12AssocGroupIdi");
__attribute__((weak)) void StubFallCtor(void*, int32 anim,
                                        int32 group,
                                        int32 downTime) {
    ++g_fallCalls;
    g_fallArgs[0] = anim;
    g_fallArgs[1] = group;
    g_fallArgs[2] = downTime;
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
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
} // extern "C"

namespace {
struct Derived : Task {
    Derived() : Task(static_cast<eWeaponType>(0), nullptr, 0.0f,
                     0, static_cast<ePedPieceTypes>(0)) {}
    int firstCalls = 0;
    CTask* CreateFirstSubTask(CPed*) override {
        ++firstCalls;
        return reinterpret_cast<CTask*>(g_sub.b);
    }
};
} // namespace

int main() {
    // Ctor / dtor / Clone / GetTaskType.
    ResetFakes();
    Task* task = MakeTask(24, Inflictor(), 12.75f, 2, 3);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    assert(!task->m_bNewTarget && !task->m_bHasAborted);
    assert(task->m_eWeaponUsed == 24);
    assert(task->m_pInflictor == Inflictor());
    assert(task->m_fDamage == 12.75f);
    assert(task->m_iPedHitDir == 2 && task->m_eHitZone == 3);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_inflictor.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pInflictor));
    assert(task->GetTaskType() == 1006);
    task->m_bNewTarget = true;
    task->m_bHasAborted = true;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_eWeaponUsed == 24 &&
           clone->m_pInflictor == Inflictor() &&
           clone->m_fDamage == 12.75f &&
           clone->m_iPedHitDir == 2 && clone->m_eHitZone == 3);
    assert(!clone->m_bNewTarget && !clone->m_bHasAborted);
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2);

    // Null inflictor: no register/cleanup.
    ResetFakes();
    task = MakeTask(0, nullptr, 1.0f, 0, 0);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // MakeAbortable: priorities 1/2 forward and latch, others
    // refuse; already-aborted short-circuits.
    ResetFakes();
    task = MakeTask(0, nullptr, 1.0f, 0, 0);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(!task->MakeAbortable(Ped(), 3, nullptr));
    assert(!task->MakeAbortable(Ped(), -1, nullptr));
    assert(g_subAbortCalls == 0);
    g_subAbortResult = false;
    assert(!task->MakeAbortable(Ped(), 1, nullptr));
    assert(!task->m_bHasAborted && g_subAbortCalls == 1);
    g_subAbortResult = true;
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(task->m_bHasAborted && g_subAbortCalls == 2);
    assert(task->MakeAbortable(Ped(), 99, nullptr));
    assert(g_subAbortCalls == 2);

    // CreateNextSubTask: discards subtask type, always nullptr;
    // aborted skips the subtask call.
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 0);
    task->m_bHasAborted = false;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 1);

    // ControlSubTask: no new target discards type, returns sub.
    task->m_bNewTarget = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subTypeCalls == 2);
    delete task;

    // ControlSubTask with new target: virtual CreateFirst.
    ResetFakes();
    Derived derived;
    derived.m_bNewTarget = true;
    assert(derived.ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(derived.firstCalls == 1);

    // CreateSubTask 200 (None), 208 (Fall), default nullptr.
    ResetFakes();
    task = MakeTask(5, Inflictor(), 9.5f, 2, 3);
    CTask* sub = task->CreateSubTask(200);
    assert(g_allocSizes.back() == 0x10);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    FreeSub(sub);
    sub = task->CreateSubTask(208);
    assert(g_allocSizes.back() == 0x28 && g_fallCalls == 1);
    assert(g_fallArgs[0] == 26 && g_fallArgs[1] == 0 &&
           g_fallArgs[2] == 1000);
    FreeSub(sub);
    assert(task->CreateSubTask(999) == nullptr);
    assert(task->CreateSubTask(-1) == nullptr);
    delete task;
    task = MakeTask(5, nullptr, 9.5f, 1, 3);
    sub = task->CreateSubTask(208);
    assert(g_fallArgs[0] == 20); // dir != 2
    FreeSub(sub);
    delete task;

    // CreateSubTask 1008 (BeHit): attacker only when inflictor
    // type bits == 3; fields incl. anim 191/group 0, hit power
    // truncates damage.
    ResetFakes();
    Put<uint8>(g_inflictor.b, 0x5A, 0x0B); // & 7 == 3
    task = MakeTask(5, Inflictor(), 9.9f, 2, 3);
    const int regBefore = g_registerCalls;
    sub = task->CreateSubTask(1008);
    assert(g_allocSizes.back() == 0x38);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<void*>(sub, 0x10) == g_inflictor.b);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<int32>(sub, 0x1C) == 191);
    assert(Get<int32>(sub, 0x20) == 0);
    assert(Get<int32>(sub, 0x24) == 3);
    assert(Get<int32>(sub, 0x28) == 9);
    assert(Get<int32>(sub, 0x2C) == 2);
    assert(Get<void*>(sub, 0x30) == nullptr);
    assert(g_registerCalls == regBefore + 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x10));
    FreeSub(sub);
    delete task;

    ResetFakes();
    Put<uint8>(g_inflictor.b, 0x5A, 0x02); // & 7 != 3
    task = MakeTask(5, Inflictor(), -3.5f, 0, 1);
    sub = task->CreateSubTask(1008);
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<int32>(sub, 0x28) == -3);
    assert(g_registerCalls == 1); // ctor only
    FreeSub(sub);
    delete task;

    // CreateFirst: zone != 3 -> 1008; clears m_bNewTarget.
    ResetFakes();
    task = MakeTask(5, nullptr, 4.0f, 0, 2);
    task->m_bNewTarget = true;
    sub = task->CreateFirstSubTask(Ped());
    assert(!task->m_bNewTarget);
    assert(g_allocSizes.back() == 0x38 && g_fallCalls == 0);
    FreeSub(sub);
    delete task;

    // Zone 3, weapon <= 8, health float < 30 -> 208; >= 30 or
    // weapon > 8 -> 1008.
    ResetFakes();
    Put<float>(g_ped.b, 0x6AC, 29.5f);
    task = MakeTask(8, nullptr, 4.0f, 2, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_fallCalls == 1 && g_fallArgs[0] == 26);
    FreeSub(sub);
    delete task;
    ResetFakes();
    Put<float>(g_ped.b, 0x6AC, 30.0f);
    task = MakeTask(8, nullptr, 4.0f, 2, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_fallCalls == 0 && g_allocSizes.back() == 0x38);
    FreeSub(sub);
    delete task;
    ResetFakes();
    Put<float>(g_ped.b, 0x6AC, 1.0f);
    task = MakeTask(9, nullptr, 4.0f, 2, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_fallCalls == 0 && g_allocSizes.back() == 0x38);
    FreeSub(sub);
    delete task;

    // Player + weapon >= 10 + pad input/target -> 200; no input
    // falls through to normal (zone 2 -> 1008); pad+0x110 set
    // skips the pad checks entirely.
    ResetFakes();
    g_isPlayer = true;
    g_getTarget = true;
    task = MakeTask(10, nullptr, 4.0f, 0, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_getPadCalls == 1 && g_getPadArg == 0);
    assert(g_getTargetCalls == 1 && !g_getTargetArg);
    assert(g_allocSizes.back() == 0x10);
    FreeSub(sub);
    delete task;

    ResetFakes();
    g_isPlayer = true;
    Put<uint16>(g_pad.b, 0x12, 7);
    task = MakeTask(24, nullptr, 4.0f, 0, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x10);
    FreeSub(sub);
    delete task;

    ResetFakes();
    g_isPlayer = true;
    task = MakeTask(24, nullptr, 4.0f, 0, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_getTargetCalls == 1);
    assert(g_allocSizes.back() == 0x38); // normal 1008
    FreeSub(sub);
    delete task;

    ResetFakes();
    g_isPlayer = true;
    g_getTarget = true;
    Put<uint16>(g_pad.b, 0x110, 1);
    task = MakeTask(24, nullptr, 4.0f, 0, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_getTargetCalls == 0);
    assert(g_allocSizes.back() == 0x38);
    FreeSub(sub);
    delete task;

    // Weapon < 10 on player: no pad access.
    ResetFakes();
    g_isPlayer = true;
    task = MakeTask(9, nullptr, 4.0f, 0, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_getPadCalls == 0);
    FreeSub(sub);
    delete task;

    // Knockback: zone 3, ped bit2 set, weapon 25. Inflictor at
    // (3,4) via matrix, ped at (0,0) via +0x08: force
    // (-3,-4,5), ped qword bit1 cleared, then 208.
    ResetFakes();
    // ped+0x58B is the top byte of the qword at ped+0x584.
    Put<uint64>(g_ped.b, 0x584, (uint64(4) << 56) | 0xFF);
    Put<void*>(g_inflictor.b, 0x18, g_infMatrix.b);
    Put<float>(g_infMatrix.b, 0x30, 3.0f);
    Put<float>(g_infMatrix.b, 0x34, 4.0f);
    task = MakeTask(25, Inflictor(), 4.0f, 1, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_forceCalls == 1 && g_forcePed == g_ped.b);
    assert(Near(g_force[0], -3.0f) && Near(g_force[1], -4.0f) &&
           g_force[2] == 5.0f);
    assert(Get<uint64>(g_ped.b, 0x584) ==
           ((uint64(4) << 56) | 0xFD));
    assert(g_fallCalls == 1 && g_fallArgs[0] == 20);
    FreeSub(sub);
    delete task;

    // Weapon 27 also knocks back; ped matrix position used.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x58B, 4);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<float>(g_pedMatrix.b, 0x30, 1.0f);
    Put<float>(g_pedMatrix.b, 0x34, 1.0f);
    Put<float>(g_inflictor.b, 0x08, 1.0f);
    Put<float>(g_inflictor.b, 0x0C, 3.0f);
    task = MakeTask(27, Inflictor(), 4.0f, 2, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_forceCalls == 1);
    assert(Near(g_force[0], 0.0f) && Near(g_force[1], -5.0f));
    assert(g_fallArgs[0] == 26);
    FreeSub(sub);
    delete task;

    // Zero distance quirk: force (-5, -5*dy, 5), dy = 0 here.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x58B, 4);
    task = MakeTask(25, Inflictor(), 4.0f, 0, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_forceCalls == 1);
    assert(g_force[0] == -5.0f && g_force[1] == 0.0f &&
           g_force[2] == 5.0f);
    FreeSub(sub);
    delete task;

    // Weapon 24: knockback only for non-player; player with
    // bit2 set falls to health check (weapon > 8 -> 1008, but
    // pad path first: pad+0x110 set to skip 200).
    ResetFakes();
    Put<uint8>(g_ped.b, 0x58B, 4);
    Put<float>(g_inflictor.b, 0x08, 0.0f);
    Put<float>(g_inflictor.b, 0x0C, 2.0f);
    task = MakeTask(24, Inflictor(), 4.0f, 0, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_forceCalls == 1 && g_fallCalls == 1);
    FreeSub(sub);
    delete task;

    ResetFakes();
    g_isPlayer = true;
    Put<uint8>(g_ped.b, 0x58B, 4);
    Put<uint16>(g_pad.b, 0x110, 1);
    task = MakeTask(24, Inflictor(), 4.0f, 0, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_forceCalls == 0 && g_fallCalls == 0);
    assert(g_allocSizes.back() == 0x38);
    FreeSub(sub);
    delete task;

    // Bit2 set but ordinary weapon <= 8: health check applies.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x58B, 4);
    Put<float>(g_ped.b, 0x6AC, 10.0f);
    task = MakeTask(5, nullptr, 4.0f, 2, 3);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_forceCalls == 0 && g_fallCalls == 1);
    FreeSub(sub);
    delete task;

    std::printf("test_task_complex_react_to_attack OK\n");
    return 0;
}
