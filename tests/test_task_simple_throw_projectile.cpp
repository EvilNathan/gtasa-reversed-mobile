// Host tests for CTaskSimpleThrowProjectile
// (source/game/Task/TaskSimpleThrowProjectile.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No libc/libm/std::
// stubs, and no stub for this class's own vtable/typeinfo.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "game/Task/TaskSimpleThrowProjectile.h"

namespace {
struct Raw {
    alignas(8) char b[0xA00];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

using Task = CTaskSimpleThrowProjectile;

Raw g_ped, g_info, g_anim, g_entity, g_entity2, g_matrix;
Raw g_playerData, g_bone, g_event;
void* g_clump = reinterpret_cast<void*>(0xC10);
void* g_hierarchy = reinterpret_cast<void*>(0x1110);
alignas(8) char g_matrices[0x400];
std::vector<std::pair<void*, void**>> g_registerCalls;
std::vector<std::pair<void*, void**>> g_cleanupCalls;
struct CallbackCall {
    void* anim;
    void* cb;
    void* data;
};
std::vector<CallbackCall> g_callbackCalls;
std::vector<std::pair<int32, int32>> g_weaponInfoCalls;
int32 g_isPlayer = 0;
struct BlendCall {
    void* clump;
    int32 group, animId;
    float blend;
};
std::vector<BlendCall> g_blendCalls;
std::vector<std::size_t> g_allocSizes;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
bool g_registerSetsTimer = false;
int32 g_eventType = 9;
int g_eventTypeCalls = 0;
void* g_transformMatrix = nullptr;
struct FireCall {
    void* weapon;
    void* entity;
    CVector origin, target;
    bool sameVec;
    void* targetEntity;
    CVector* targetPos;
    CVector targetPosValue;
    void* arg;
};
std::vector<FireCall> g_fireCalls;

int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
void* g_eventVtable[3] = {nullptr, nullptr,
                          reinterpret_cast<void*>(&FakeEventType)};

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
CEntity* Entity2() {
    return reinterpret_cast<CEntity*>(g_entity2.b);
}
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
void SetWeaponType(int32 type) { Put<int32>(g_ped.b, 0x770, type); }
void SetAnim(int16 id, float current, float step, uint8 flags) {
    Put<float>(g_anim.b, 0x34, 9.0f);
    Put<float>(g_anim.b, 0x38, current);
    Put<float>(g_anim.b, 0x40, step);
    Put<int16>(g_anim.b, 0x44, id);
    Put<uint8>(g_anim.b, 0x46, flags);
}

void ResetFakes() {
    g_registerCalls.clear();
    g_cleanupCalls.clear();
    g_callbackCalls.clear();
    g_weaponInfoCalls.clear();
    g_blendCalls.clear();
    g_allocSizes.clear();
    g_fireCalls.clear();
    g_isPlayer = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerSetsTimer = false;
    g_eventType = 9;
    g_eventTypeCalls = 0;
    g_transformMatrix = nullptr;
    for (Raw* r : {&g_ped, &g_info, &g_anim, &g_entity,
                   &g_entity2, &g_matrix, &g_playerData, &g_bone,
                   &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    // Ped: clump, player data, bone ptr, slot 2 weapon type 16.
    Put<void*>(g_ped.b, 0x20, g_clump);
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
    Put<void*>(g_ped.b, 0x5C8, g_bone.b);
    Put<int32>(g_bone.b, 0x18, 7);
    Put<int8>(g_ped.b, 0x8DC, 2);
    SetWeaponType(16);
    // WeaponInfo: flag bit0, group 55, offset vec, thresholds.
    Put<uint8>(g_info.b, 0x19, 1);
    Put<int32>(g_info.b, 0x1C, 55);
    Put<CVector>(g_info.b, 0x24, CVector(1.0f, 2.0f, 3.0f));
    Put<float>(g_info.b, 0x48, 0.5f);
    Put<float>(g_info.b, 0x54, 0.75f);
    Put<void*>(g_event.b, 0x0, g_eventVtable);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* e, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** ref) {
    g_registerCalls.emplace_back(e, ref);
    if (g_registerSetsTimer)
        timerMs = 777;
}
__attribute__((weak)) void StubCleanup(void* e, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* e, void** ref) {
    g_cleanupCalls.emplace_back(e, ref);
}
__attribute__((weak)) void StubSetFinish(void* anim, void* cb,
                                         void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinish(void* anim, void* cb,
                                         void* data) {
    g_callbackCalls.push_back({anim, cb, data});
}
__attribute__((weak)) int32 StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) int32 StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 animId, float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 animId, float blend) {
    g_blendCalls.push_back({clump, group, animId, blend});
    return g_anim.b;
}
__attribute__((weak)) void StubFire(void* weapon, void* entity,
                                    CVector* origin,
                                    CVector* target,
                                    void* targetEntity,
                                    CVector* targetPos, void* arg)
    asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");
__attribute__((weak)) void StubFire(void* weapon, void* entity,
                                    CVector* origin,
                                    CVector* target,
                                    void* targetEntity,
                                    CVector* targetPos, void* arg) {
    FireCall call;
    call.weapon = weapon;
    call.entity = entity;
    call.origin = *origin;
    call.target = *target;
    call.sameVec = origin == target;
    call.targetEntity = targetEntity;
    call.targetPos = targetPos;
    call.targetPosValue =
        targetPos ? *targetPos : CVector(-1.0f, -1.0f, -1.0f);
    call.arg = arg;
    g_fireCalls.push_back(call);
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
void StubBaseCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubBaseDtor(void*) { ++g_baseDtorCalls; }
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
void StubDefaultCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCB(void*, void*) {}
void* StubGetWeaponInfo(int32 type, int32 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32 type, int32 skill) {
    g_weaponInfoCalls.emplace_back(type, skill);
    return g_info.b;
}
void* StubGetHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* StubGetHierarchy(void* clump) {
    assert(clump == g_clump);
    return g_hierarchy;
}
int32 StubIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 StubIDGetIndex(void* hierarchy, int32 id) {
    assert(hierarchy == g_hierarchy && id == 7);
    return 3;
}
void* StubGetMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* StubGetMatrixArray(void* hierarchy) {
    assert(hierarchy == g_hierarchy);
    return g_matrices;
}
void StubTransform(CVector* out, const CVector* in, int32 count,
                   const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void StubTransform(CVector* out, const CVector* in, int32 count,
                   const void* matrix) {
    assert(count == 1 && out == in);
    g_transformMatrix = const_cast<void*>(matrix);
    out->x += 10.0f;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        timerMs = 100;
        g_registerSetsTimer = true; // proves counter read after
        Task* task = new Task(Entity(), CVector(1.0f, 2.0f, 3.0f));
        assert(g_allocSizes.back() == 0x38);
        assert(g_baseCtorCalls == 1);
        assert(task->GetTaskType() == 1018);
        assert(!task->m_bIsFinished &&
               !task->m_bStartThrowFinished &&
               !task->m_bButtonReleased);
        assert(task->m_pAnim == nullptr);
        assert(task->m_pTargetEntity == Entity());
        assert(task->m_vecTargetPos.x == 1.0f &&
               task->m_vecTargetPos.z == 3.0f);
        assert(task->m_nButtonCounter == 777);
        assert(Get<uint8>(task, 0x13) == 0xAB); // pad untouched
        assert(Get<uint8>(task, 0x17) == 0xAB);
        assert(g_registerCalls.size() == 1 &&
               g_registerCalls[0].first == g_entity.b &&
               g_registerCalls[0].second ==
                   reinterpret_cast<void**>(
                       &task->m_pTargetEntity));
        g_registerSetsTimer = false;
        timerMs = 500;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pTargetEntity == Entity());
        assert(clone->m_vecTargetPos.y == 2.0f);
        assert(clone->m_nButtonCounter == 500);
        assert(g_registerCalls.size() == 2);
        delete clone;
        assert(g_cleanupCalls.size() == 1 &&
               g_cleanupCalls[0].first == g_entity.b);
        // Dtor with a live anim: default callback, no blend
        // float write, then target cleanup + base dtor.
        task->m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 9.0f);
        delete task;
        assert(g_callbackCalls.size() == 1 &&
               g_callbackCalls[0].anim == g_anim.b &&
               g_callbackCalls[0].cb ==
                   reinterpret_cast<void*>(&StubDefaultCB) &&
               g_callbackCalls[0].data == nullptr);
        assert(Get<float>(g_anim.b, 0x34) == 9.0f);
        assert(g_cleanupCalls.size() == 2);
        assert(g_baseDtorCalls == 2);
        // Null target: no register/cleanup.
        Task bare(nullptr, CVector(0.0f, 0.0f, 0.0f));
        assert(g_registerCalls.size() == 2);
    }

    // MakeAbortable quirks.
    ResetFakes();
    {
        Task task(nullptr, CVector(0.0f, 0.0f, 0.0f));
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 9.0f);
        assert(task.MakeAbortable(Ped(), 2, Event()));
        assert(g_eventTypeCalls == 0); // event ignored
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(task.m_pAnim == nullptr);
        assert(!task.m_bIsFinished); // quirk: not set
        // Priority 2 without anim: still true, nothing set.
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(!task.m_bIsFinished);
        // Event 9, bytes 0x48+0x0D: -4.0 and finished.
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<uint8>(g_event.b, 0x48, 1);
        Put<uint8>(g_event.b, 0xD, 1);
        assert(task.MakeAbortable(Ped(), 0, Event()));
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
        // Event 9 via 0x2D bit1 only, no anim: finished set.
        ResetFakes();
        Task task2(nullptr, CVector(0.0f, 0.0f, 0.0f));
        Put<uint8>(g_event.b, 0x2D, 2);
        assert(task2.MakeAbortable(Ped(), 1, Event()));
        assert(task2.m_bIsFinished);
        // Event 9, no gate bytes: nothing happens.
        ResetFakes();
        Task task3(nullptr, CVector(0.0f, 0.0f, 0.0f));
        Put<uint8>(g_event.b, 0x48, 1); // 0x0D clear, 0x2D clear
        assert(task3.MakeAbortable(Ped(), 1, Event()));
        assert(!task3.m_bIsFinished);
        // Other event type / null event: nothing.
        g_eventType = 8;
        Put<uint8>(g_event.b, 0xD, 1);
        assert(task3.MakeAbortable(Ped(), 1, Event()));
        assert(task3.MakeAbortable(Ped(), 1, nullptr));
        assert(!task3.m_bIsFinished);
    }

    // ControlThrow.
    ResetFakes();
    {
        timerMs = 1000;
        Task task(Entity(), CVector(0.0f, 0.0f, 0.0f));
        g_registerCalls.clear();
        timerMs = 1400;
        CVector pos(4.0f, 5.0f, 6.0f);
        assert(!task.ControlThrow(true, Entity2(), &pos));
        assert(task.m_bButtonReleased);
        assert(task.m_nButtonCounter == 400);
        assert(task.m_pTargetEntity == Entity2());
        assert(g_cleanupCalls.size() == 1 &&
               g_cleanupCalls[0].first == g_entity.b);
        assert(g_registerCalls.size() == 1 &&
               g_registerCalls[0].first == g_entity2.b);
        assert(task.m_vecTargetPos.x == 4.0f &&
               task.m_vecTargetPos.z == 6.0f);
        // No second release edge; same/null target no-op.
        timerMs = 2000;
        assert(!task.ControlThrow(true, Entity2(), nullptr));
        assert(task.m_nButtonCounter == 400);
        assert(!task.ControlThrow(false, nullptr, nullptr));
        assert(g_registerCalls.size() == 1 &&
               g_cleanupCalls.size() == 1);
        // Finished: true, nothing applied.
        task.m_bIsFinished = true;
        assert(task.ControlThrow(true, Entity(), &pos));
        assert(task.m_pTargetEntity == Entity2());
    }

    // Finish callback two stages.
    ResetFakes();
    {
        Task task(nullptr, CVector(0.0f, 0.0f, 0.0f));
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Task::FinishAnimThrowProjectileCB(task.m_pAnim, &task);
        assert(task.m_bStartThrowFinished && !task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        Task::FinishAnimThrowProjectileCB(nullptr, &task);
        assert(task.m_bIsFinished && task.m_pAnim == nullptr);
    }

    // StartAnim selection.
    ResetFakes();
    {
        Task task(nullptr, CVector(0.0f, 0.0f, 0.0f));
        task.StartAnim(Ped()); // stage 1
        assert(g_weaponInfoCalls.back() ==
               std::make_pair(16, 1));
        assert(g_blendCalls.size() == 1 &&
               g_blendCalls[0].clump == g_clump &&
               g_blendCalls[0].group == 55 &&
               g_blendCalls[0].animId == 228 &&
               g_blendCalls[0].blend == 16.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
        assert(g_callbackCalls.size() == 1 &&
               g_callbackCalls[0].cb ==
                   reinterpret_cast<void*>(
                       &Task::FinishAnimThrowProjectileCB) &&
               g_callbackCalls[0].data == &task);
        // Stage 2, near + zero vec + not released + type 16.
        task.m_bStartThrowFinished = true;
        task.StartAnim(Ped());
        assert(g_blendCalls.back().animId == 230 &&
               g_blendCalls.back().blend == 1000.0f);
        // Released -> 229; weapon type 39 -> 229.
        task.m_bButtonReleased = true;
        task.StartAnim(Ped());
        assert(g_blendCalls.back().animId == 229);
        task.m_bButtonReleased = false;
        SetWeaponType(39);
        task.StartAnim(Ped());
        assert(g_blendCalls.back().animId == 229);
        SetWeaponType(16);
        // Far vec (>100 sq) -> 230 even when released.
        task.m_bButtonReleased = true;
        task.m_vecTargetPos = CVector(11.0f, 0.0f, 0.0f);
        task.StartAnim(Ped());
        assert(g_blendCalls.back().animId == 230);
        // Boundary exactly 100 -> near (229 when released).
        task.m_vecTargetPos = CVector(10.0f, 0.0f, 0.0f);
        task.StartAnim(Ped());
        assert(g_blendCalls.back().animId == 229);
        // Far target entity via matrix position -> 230.
        Task task2(Entity(), CVector(0.0f, 0.0f, 0.0f));
        task2.m_bStartThrowFinished = true;
        task2.m_bButtonReleased = true;
        Put<void*>(g_entity.b, 0x18, g_matrix.b);
        Put<CVector>(g_matrix.b, 0x30,
                     CVector(0.0f, 0.0f, 20.0f));
        task2.StartAnim(Ped());
        assert(g_blendCalls.back().animId == 230);
        // Near target, far vec still wins (fallthrough).
        Put<CVector>(g_matrix.b, 0x30, CVector(1.0f, 0.0f, 0.0f));
        task2.m_vecTargetPos = CVector(0.0f, 11.0f, 0.0f);
        task2.StartAnim(Ped());
        assert(g_blendCalls.back().animId == 230);
    }

    // ProcessPed gates.
    ResetFakes();
    {
        Task task(nullptr, CVector(0.0f, 0.0f, 0.0f));
        task.m_bIsFinished = true;
        assert(task.ProcessPed(Ped()));
        assert(g_weaponInfoCalls.size() == 1); // info still read
        task.m_bIsFinished = false;
        Put<uint8>(g_info.b, 0x19, 0); // flag bit0 clear
        assert(task.ProcessPed(Ped()));
        Put<uint8>(g_info.b, 0x19, 1);
        // No anim -> StartAnim, false.
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls.size() == 1 &&
               g_blendCalls[0].animId == 228);
        // Anim 228 / below threshold / window missed / flags.
        SetAnim(228, 1.0f, 0.1f, 1);
        assert(!task.ProcessPed(Ped()) && g_fireCalls.empty());
        SetAnim(229, 0.5f, 0.1f, 1); // current == threshold
        assert(!task.ProcessPed(Ped()) && g_fireCalls.empty());
        SetAnim(229, 0.9f, 0.1f, 1); // 0.8 > 0.5: window missed
        assert(!task.ProcessPed(Ped()) && g_fireCalls.empty());
        SetAnim(229, 0.55f, 0.1f, 0); // flag bit0 clear
        assert(!task.ProcessPed(Ped()) && g_fireCalls.empty());
    }

    // ProcessPed fire: NPC, target entity position copied.
    ResetFakes();
    {
        Task task(Entity(), CVector(9.0f, 9.0f, 9.0f));
        Put<CVector>(g_entity.b, 0x8, CVector(3.0f, 4.0f, 5.0f));
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        SetAnim(229, 0.55f, 0.1f, 1);
        Put<float>(g_playerData.b, 0x38, -7.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_fireCalls.size() == 1);
        const FireCall& call = g_fireCalls[0];
        assert(call.weapon ==
               static_cast<void*>(g_ped.b + 0x770));
        assert(call.entity == g_ped.b);
        assert(call.sameVec);
        assert(call.origin.x == 11.0f && call.origin.y == 2.0f &&
               call.origin.z == 3.0f); // info vec + transform
        assert(call.targetEntity == nullptr && call.arg == nullptr);
        assert(call.targetPos == &task.m_vecTargetPos);
        assert(call.targetPosValue.x == 3.0f &&
               call.targetPosValue.z == 5.0f);
        assert(task.m_vecTargetPos.y == 4.0f);
        assert(g_transformMatrix == g_matrices + 3 * 0x40);
        // NPC: charge untouched.
        assert(Get<float>(g_playerData.b, 0x38) == -7.0f);
        // Target at origin -> null target pos (quirk).
        Put<CVector>(g_entity.b, 0x8, CVector(0.0f, 0.0f, 0.0f));
        assert(!task.ProcessPed(Ped()));
        assert(g_fireCalls.back().targetPos == nullptr);
    }

    // ProcessPed fire: player charge, caps, 230 threshold,
    // zero vec without target.
    ResetFakes();
    {
        g_isPlayer = 1;
        timerMs = 1000;
        Task task(nullptr, CVector(0.0f, 0.0f, 0.0f));
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        // 230 threshold 0.75: 0.7 does not fire.
        SetAnim(230, 0.7f, 0.1f, 1);
        assert(!task.ProcessPed(Ped()) && g_fireCalls.empty());
        // Not released: counter = timer - counter, capped.
        SetAnim(230, 0.8f, 0.1f, 1);
        timerMs = 1000 + 5000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nButtonCounter == 0x215);
        assert(Get<float>(g_playerData.b, 0x38) ==
               0x215 * 50.0f / 1000.0f);
        assert(g_fireCalls.back().targetPos == nullptr);
        // Released: counter kept, capped at 0x215.
        task.m_bButtonReleased = true;
        task.m_nButtonCounter = 0x300;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nButtonCounter == 0x215);
        // Released under cap: counter and charge as-is.
        task.m_nButtonCounter = 200;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nButtonCounter == 200);
        assert(Get<float>(g_playerData.b, 0x38) == 10.0f);
    }

    std::printf("test_task_simple_throw_projectile: OK\n");
    return 0;
}
