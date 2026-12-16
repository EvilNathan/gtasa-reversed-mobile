// Host tests for CTaskInteriorSitInChair
// (source/game/Task/TaskInteriorSitInChair.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// vtable/typeinfo stubs for this class: rand/srand are real
// (seeds are searched for the roll bucket under test).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskInteriorSitInChair.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_matrix, g_clump, g_anim, g_anim2, g_info, g_info2,
    g_group;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
int g_finishCalls = 0, g_deleteCbCalls = 0;
void *g_finishAnim = nullptr, *g_finishFn = nullptr,
     *g_finishData = nullptr;
void *g_deleteCbAnim = nullptr, *g_deleteCbFn = nullptr,
     *g_deleteCbData = nullptr;
int g_moveStateCalls = 0, g_moveState = -1;
int g_assocCalls = 0, g_assocAnim = -1;
void* g_assocResult = nullptr;
int g_animsLoadedCalls = 0, g_animsLoadedArg = -1;
uint8 g_animsLoaded = 1;
int g_limitCalls = 0;
float g_limitArg = 0;
int g_angleCalls = 0;
float g_angleArgs[4] = {0, 0, 0, 0};
int g_rotateCalls = 0;
void* g_rotateMatrix = nullptr;
float g_rotateAngle = 0;
int g_mulCalls = 0;
const void* g_mulMatrix = nullptr;
CVector g_mulVec{0, 0, 0};
int g_isLookingCalls = 0;
uint8 g_looking = 0;
int g_abortLookCalls = 0, g_abortLookTime = -1;
void* g_abortLookPed = nullptr;
int g_lookAtCalls = 0;
const char* g_lookAtName = nullptr;
void *g_lookAtPed = nullptr, *g_lookAtEntity = nullptr,
     *g_lookAtPos = nullptr;
int32 g_lookAtA = 0, g_lookAtB = 0, g_lookAtE = 0, g_lookAtF = 0;
uint8 g_lookAtC = 0, g_lookAtG = 0;
float g_lookAtD = 0;
int g_groupCalls = 0;
void* g_groupResult = nullptr;
int g_findCalls = 0, g_findType = -1;
void* g_findGroup = nullptr;
CVector g_findPos{0, 0, 0};
float g_findMaxDist = 0;
void* g_findInfoResult = nullptr;
uint8 g_findReturn = 1;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0;
    g_blendResult = g_anim2.b;
    g_finishCalls = g_deleteCbCalls = 0;
    g_finishAnim = g_finishFn = g_finishData = nullptr;
    g_deleteCbAnim = g_deleteCbFn = g_deleteCbData = nullptr;
    g_moveStateCalls = 0;
    g_moveState = -1;
    g_assocCalls = 0;
    g_assocAnim = -1;
    g_assocResult = nullptr;
    g_animsLoadedCalls = 0;
    g_animsLoadedArg = -1;
    g_animsLoaded = 1;
    g_limitCalls = 0;
    g_limitArg = 0;
    g_angleCalls = 0;
    g_rotateCalls = 0;
    g_rotateMatrix = nullptr;
    g_rotateAngle = 0;
    g_mulCalls = 0;
    g_mulMatrix = nullptr;
    g_mulVec = CVector{0, 0, 0};
    g_isLookingCalls = 0;
    g_looking = 0;
    g_abortLookCalls = 0;
    g_abortLookTime = -1;
    g_abortLookPed = nullptr;
    g_lookAtCalls = 0;
    g_lookAtName = nullptr;
    g_lookAtPed = g_lookAtEntity = g_lookAtPos = nullptr;
    g_lookAtA = g_lookAtB = g_lookAtE = g_lookAtF = 0;
    g_lookAtC = g_lookAtG = 0;
    g_lookAtD = 0;
    g_groupCalls = 0;
    g_groupResult = g_group.b;
    g_findCalls = 0;
    g_findType = -1;
    g_findGroup = nullptr;
    g_findPos = CVector{0, 0, 0};
    g_findMaxDist = 0;
    g_findInfoResult = g_info2.b;
    g_findReturn = 1;
    for (Raw* r : {&g_ped, &g_matrix, &g_clump, &g_anim, &g_anim2,
                   &g_info, &g_info2, &g_group})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x18, g_matrix.b); // matrix
    Put<void*>(g_ped.b, 0x20, g_clump.b);  // clump
    // Identity basis in the matrix.
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
}
using Task = CTaskInteriorSitInChair;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
InteriorInfo_t* Info() {
    return reinterpret_cast<InteriorInfo_t*>(g_info.b);
}
void SetAnimId(void* anim, int16 id) { Put<int16>(anim, 0x44, id); }

// Search a seed whose first scaled roll lands in [lo, hi],
// leaving rand() re-seeded so the code under test replays it.
int SeedForRoll(float scale, int lo, int hi) {
    for (int seed = 1; seed < 1000000; ++seed) {
        std::srand(seed);
        const int roll = static_cast<int>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * scale);
        if (roll >= lo && roll <= hi) {
            std::srand(seed);
            return roll;
        }
    }
    assert(false);
    return -1;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
struct Vec3 {
    float x, y, z;
};
// Reversed definitions elsewhere (Timer.cpp / TaskCarUtils.cpp):
// weak here.
__attribute__((weak)) uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 10000;
__attribute__((weak)) Vec3 chairAnimOffset
    asm("_ZN13CCarEnterExit24ms_vecPedChairAnimOffsetE") = {1, 2, 3};
// Not defined in the repo yet (weak inert in collision_stubs):
// strong here.
char interiorMan[64] asm("g_interiorMan");
char ikChainMan[64] asm("g_ikChainMan");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return g_blendResult;
}
__attribute__((weak)) void StubSetFinish(void* anim, void* fn,
                                         void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinish(void* anim, void* fn,
                                         void* data) {
    ++g_finishCalls;
    g_finishAnim = anim;
    g_finishFn = fn;
    g_finishData = data;
}
__attribute__((weak)) void StubSetDelete(void* anim, void* fn,
                                         void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDelete(void* anim, void* fn,
                                         void* data) {
    ++g_deleteCbCalls;
    g_deleteCbAnim = anim;
    g_deleteCbFn = fn;
    g_deleteCbData = data;
}
__attribute__((weak)) void* StubGetAssoc(void*, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void*, uint32 anim) {
    ++g_assocCalls;
    g_assocAnim = static_cast<int>(anim);
    return g_assocResult;
}
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    ++g_moveStateCalls;
    g_moveState = state;
}
__attribute__((weak)) uint8 StubAreAnimsLoaded(void*, int32 arg)
    asm("_ZN17InteriorManager_c14AreAnimsLoadedEi");
__attribute__((weak)) uint8 StubAreAnimsLoaded(void*, int32 arg) {
    ++g_animsLoadedCalls;
    g_animsLoadedArg = arg;
    return g_animsLoaded;
}
__attribute__((weak)) void* StubGetGroup(void*, void*)
    asm("_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed");
__attribute__((weak)) void* StubGetGroup(void*, void*) {
    ++g_groupCalls;
    return g_groupResult;
}
__attribute__((weak)) uint8 StubFindClosest(void* group, int32 type,
                                            CVector pos,
                                            float maxDist,
                                            void** info,
                                            void** interior,
                                            float* dist)
    asm("_ZN15InteriorGroup_c23FindClosestInteriorInfoEi7CVectorf"
        "PP14InteriorInfo_tPP10Interior_cPf");
__attribute__((weak)) uint8 StubFindClosest(void* group, int32 type,
                                            CVector pos,
                                            float maxDist,
                                            void** info,
                                            void** interior,
                                            float* dist) {
    ++g_findCalls;
    g_findGroup = group;
    g_findType = type;
    g_findPos = pos;
    g_findMaxDist = maxDist;
    *info = g_findInfoResult;
    *interior = nullptr;
    *dist = 1.0f;
    return g_findReturn;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    ++g_limitCalls;
    g_limitArg = angle;
    return angle * 2.0f;
}
__attribute__((weak)) float StubAngle(float a, float b, float c,
                                      float d)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float a, float b, float c,
                                      float d) {
    ++g_angleCalls;
    g_angleArgs[0] = a;
    g_angleArgs[1] = b;
    g_angleArgs[2] = c;
    g_angleArgs[3] = d;
    return 1.25f;
}
__attribute__((weak)) void StubRotateZ(void* matrix, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
__attribute__((weak)) void StubRotateZ(void* matrix, float angle) {
    ++g_rotateCalls;
    g_rotateMatrix = matrix;
    g_rotateAngle = angle;
}
} // extern "C"
__attribute__((weak)) CVector StubMulVec(const void* matrix,
                                         const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMulVec(const void* matrix,
                                         const CVector& vec) {
    ++g_mulCalls;
    g_mulMatrix = matrix;
    g_mulVec = vec;
    return CVector{vec.x + 10.0f, vec.y + 20.0f, vec.z + 30.0f};
}

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
uint8 StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
uint8 StubIsLooking(void*, void*) {
    ++g_isLookingCalls;
    return g_looking;
}
void StubAbortLookAt(void*, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void StubAbortLookAt(void*, void* ped, int32 time) {
    ++g_abortLookCalls;
    g_abortLookPed = ped;
    g_abortLookTime = time;
}
void StubLookAt(void*, const char* name, void* ped, void* entity,
                int32 a, int32 b, void* pos, uint8 c, float d,
                int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
void StubLookAt(void*, const char* name, void* ped, void* entity,
                int32 a, int32 b, void* pos, uint8 c, float d,
                int32 e, int32 f, uint8 g) {
    ++g_lookAtCalls;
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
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
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / untouched padding.
    ResetFakes();
    {
        Task* task = new Task(5000, Info(), 1);
        assert(task->GetTaskType() == 1407);
        assert(task->m_duration == 5000 &&
               task->m_pInteriorInfo == Info() &&
               task->m_doInstantly == 1);
        assert(task->m_pAnim == nullptr &&
               static_cast<int32>(task->m_prevAnimId) == -1);
        assert(task->m_taskTimer.m_iStartTime == 0 &&
               task->m_taskTimer.m_iDuration == 0 &&
               task->m_taskTimer.m_bIsActive == 0 &&
               task->m_taskTimer.m_bIsStopped == 0);
        assert(!task->m_updatePedPos && !task->m_taskFinished &&
               !task->m_taskAborting);
        for (int i : {0x14, 0x17, 0x21, 0x27, 0x3E, 0x3F, 0x43,
                      0x47})
            assert(Get<uint8>(task, i) == 0xAB);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);
        task->m_pAnim = Anim();
        task->m_taskFinished = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_duration == 5000 &&
               clone->m_pInteriorInfo == Info() &&
               clone->m_doInstantly == 1);
        assert(clone->m_pAnim == nullptr && !clone->m_taskFinished);
        assert(Get<uint8>(clone, 0x43) == 0xAB);
        delete clone;
        assert(g_deleteCalls == 1 && g_deleteCbCalls == 0);
        task->m_pAnim = nullptr;
        delete task;
        assert(g_deleteCalls == 2);
    }

    // Dtor: live anim gets DefaultAnimCB via SetDeleteCallback,
    // m_pAnim not nulled (quirk).
    ResetFakes();
    {
        alignas(Task) char buf[sizeof(Task)];
        Task* task = ::new (buf) Task(0, Info(), 0);
        task->m_pAnim = Anim();
        task->~Task();
        assert(g_deleteCbCalls == 1 && g_deleteCbAnim == g_anim.b &&
               g_deleteCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_deleteCbData == nullptr);
        assert(task->m_pAnim == Anim());
        assert(g_baseDtorCalls == 1 && g_finishCalls == 0);
    }

    // MakeAbortable: priority 2 (IK abort only while looking)
    // vs others.
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 4.0f);
        g_looking = 1;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_isLookingCalls == 1 && g_abortLookCalls == 1 &&
               g_abortLookPed == g_ped.b && g_abortLookTime == 250);
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_deleteCbCalls == 1 && task.m_pAnim == nullptr);
        g_looking = 0;
        assert(task.MakeAbortable(Ped(), 2, nullptr)); // no anim
        assert(g_abortLookCalls == 1 && g_deleteCbCalls == 1);
        for (int32 priority : {0, 1, 3, -1}) {
            task.m_taskAborting = 0;
            task.m_pAnim = Anim();
            assert(!task.MakeAbortable(Ped(), priority, nullptr));
            assert(task.m_taskAborting == 1);
            assert(task.m_pAnim == Anim());
        }
        assert(g_isLookingCalls == 2); // IK untouched otherwise
        task.m_pAnim = nullptr;
    }

    // FinishAnimCB variants.
    for (int16 id : {int16(0x158), int16(0x157), int16(0x159)}) {
        for (uint8 aborting : {uint8(0), uint8(1)}) {
            ResetFakes();
            Task task(0, Info(), 0);
            task.m_pAnim = Anim();
            task.m_taskAborting = aborting;
            SetAnimId(g_anim.b, id);
            Put<float>(g_anim.b, 0x34, 4.0f);
            Task::FinishAnimCB(Anim(), &task);
            assert(static_cast<int32>(task.m_prevAnimId) == id);
            assert(task.m_pAnim == nullptr);
            const bool finishes =
                id == 0x158 || (aborting && id == 0x157);
            assert(task.m_taskFinished == (finishes ? 1 : 0));
            assert(Get<float>(g_anim.b, 0x34) ==
                   (finishes ? -1000.0f : 4.0f));
        }
    }

    // ProcessPed finished, stand-up association gone: true at
    // once, no heading fix, no IK abort (quirk).
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_taskFinished = 1;
        g_looking = 1;
        assert(task.ProcessPed(Ped()));
        assert(g_moveStateCalls == 1 && g_moveState == 1);
        assert(g_assocCalls == 1 && g_assocAnim == 0x158);
        assert(g_limitCalls == 0 && g_isLookingCalls == 0 &&
               g_abortLookCalls == 0 && g_blendCalls == 0);
    }
    // Finished but association present: falls through; stand-up
    // anim reaches the IK tail and aborts the look-at.
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_taskFinished = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x158);
        g_assocResult = g_anim.b;
        g_looking = 1;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0 && g_abortLookCalls == 1 &&
               g_abortLookTime == 250);
        task.m_pAnim = nullptr;
    }

    // Aborting: anims not loaded -> true; loop anim ->
    // stand-up blend, false, no IK tail; stand-up -> +0x3C=3.
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_taskAborting = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x159);
        g_animsLoaded = 0;
        assert(task.ProcessPed(Ped()));
        assert(g_animsLoadedCalls == 1 && g_animsLoadedArg == 0);
        g_animsLoaded = 1;
        SetAnimId(g_anim2.b, 0x158);
        g_looking = 1;
        assert(!task.ProcessPed(Ped()));
        assert(g_deleteCbCalls == 1 && g_deleteCbAnim == g_anim.b);
        assert(g_blendCalls == 1 && g_blendClump == g_clump.b &&
               g_blendGroup == 0x54 && g_blendAnim == 0x158 &&
               g_blendDelta == 1000.0f);
        assert(g_finishCalls == 1 && g_finishAnim == g_anim2.b &&
               g_finishFn ==
                   reinterpret_cast<void*>(&Task::FinishAnimCB) &&
               g_finishData == &task);
        assert(task.m_updatePedPos == 1);
        assert(g_isLookingCalls == 0); // early return, no tail
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_taskAborting = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x158);
        assert(!task.ProcessPed(Ped()));
        assert(Get<float>(g_anim.b, 0x3C) == 3.0f);
        assert(g_blendCalls == 0);
        task.m_pAnim = nullptr;
    }

    // Aborting sit-down: blend delta -8, then steering block.
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_taskAborting = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x157);
        Put<float>(g_anim.b, 0x34, 4.0f);
        Put<float>(g_info.b, 0x4, 1.0f);  // info pos x
        Put<float>(g_info.b, 0x10, 0.0f); // dir x
        Put<float>(g_info.b, 0x14, 1.0f); // dir y
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        assert(!task.ProcessPed(Ped()));
        assert(Get<float>(g_anim.b, 0x34) == -8.0f);
        assert(Near(Get<float>(g_ped.b, 0x634), 0.02f));
        assert(Near(Get<float>(g_ped.b, 0x638), 0.0f));
        assert(g_angleCalls == 1 && g_angleArgs[0] == 0.0f &&
               g_angleArgs[1] == 1.0f && g_angleArgs[2] == 0.0f &&
               g_angleArgs[3] == 0.0f);
        assert(Near(Get<float>(g_ped.b, 0x6C8), 2.5f)); // doubled
        assert(Get<float>(g_ped.b, 0x6C4) == 0.5f);     // kept
        task.m_pAnim = nullptr;
    }

    // No anim, prev -1, instantly: loop blend + task timer +
    // updatePedPos; IK tail rolls low and stops.
    ResetFakes();
    {
        Task task(5000, Info(), 1);
        SetAnimId(g_anim2.b, 0x159);
        SeedForRoll(1000.0f, 0, 980);
        assert(!task.ProcessPed(Ped()));
        assert(g_animsLoadedCalls == 1 && g_animsLoadedArg == 0);
        assert(g_blendAnim == 0x159 && g_blendDelta == 1000.0f &&
               g_blendGroup == 0x54);
        assert(task.m_taskTimer.m_bIsActive == 1 &&
               task.m_taskTimer.m_iStartTime ==
                   static_cast<int32>(timeInMilliseconds) &&
               task.m_taskTimer.m_iDuration == 5000);
        assert(task.m_updatePedPos == 1);
        assert(g_isLookingCalls == 1 && g_groupCalls == 0 &&
               g_lookAtCalls == 0);
        task.m_pAnim = nullptr;
    }
    // No anim, prev -1, not instantly: sit-down blend 4.0,
    // tail aborts a live look-at.
    ResetFakes();
    {
        Task task(5000, Info(), 0);
        SetAnimId(g_anim2.b, 0x157);
        g_looking = 1;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendAnim == 0x157 && g_blendDelta == 4.0f);
        assert(task.m_taskTimer.m_bIsActive == 0);
        assert(g_abortLookCalls == 1);
        task.m_pAnim = nullptr;
    }
    // No anim, prev sit-down, negative duration: loop blend,
    // timer not started.
    ResetFakes();
    {
        Task task(-1, Info(), 0);
        task.m_prevAnimId = static_cast<AnimationId>(0x157);
        SetAnimId(g_anim2.b, 0x159);
        SeedForRoll(1000.0f, 0, 980);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendAnim == 0x159);
        assert(task.m_taskTimer.m_bIsActive == 0);
        task.m_pAnim = nullptr;
    }
    // No anim, other prev id / anims not loaded: nothing
    // starts, tail still runs.
    for (bool loaded : {true, false}) {
        ResetFakes();
        Task task(0, Info(), 1);
        task.m_prevAnimId = static_cast<AnimationId>(0x158);
        g_animsLoaded = loaded ? 1 : 0;
        g_looking = 1;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0 && g_abortLookCalls == 1);
    }

    // updatePedPos with loop anim: chair offset through matrix,
    // heading flips by pi, position written to matrix, z kept.
    for (bool withMatrix : {true, false}) {
        ResetFakes();
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x159);
        task.m_updatePedPos = 1;
        Put<float>(g_matrix.b, 0x38, 7.0f); // matrix pos z
        Put<float>(g_ped.b, 0x10, 9.0f);    // ped pos z
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        if (!withMatrix)
            Put<void*>(g_ped.b, 0x18, nullptr);
        SeedForRoll(1000.0f, 0, 980);
        assert(!task.ProcessPed(Ped()));
        assert(g_mulCalls == 1 &&
               g_mulMatrix == (withMatrix ? g_matrix.b : nullptr) &&
               g_mulVec.x == 1.0f && g_mulVec.y == 2.0f &&
               g_mulVec.z == 3.0f);
        const float heading = (0.5f + 3.1415927410125732f) * 2.0f;
        assert(Near(Get<float>(g_ped.b, 0x6C4), heading));
        assert(Near(Get<float>(g_ped.b, 0x6C8), heading));
        if (withMatrix) {
            assert(g_rotateCalls == 1 &&
                   g_rotateMatrix == g_matrix.b &&
                   Near(g_rotateAngle, heading));
            assert(Get<float>(g_matrix.b, 0x30) == 11.0f &&
                   Get<float>(g_matrix.b, 0x34) == 22.0f &&
                   Get<float>(g_matrix.b, 0x38) == 7.0f);
        } else {
            assert(g_rotateCalls == 0);
            assert(Near(Get<float>(g_ped.b, 0x14), heading));
            assert(Get<float>(g_ped.b, 0x8) == 11.0f &&
                   Get<float>(g_ped.b, 0xC) == 22.0f &&
                   Get<float>(g_ped.b, 0x10) == 9.0f);
        }
        assert(task.m_updatePedPos == 0);
        task.m_pAnim = nullptr;
    }
    // updatePedPos with stand-up: offset applied, no heading
    // flip. Other anim: position rewritten unchanged.
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x158);
        task.m_updatePedPos = 1;
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        assert(!task.ProcessPed(Ped()));
        assert(g_mulCalls == 1 && g_limitCalls == 0 &&
               Get<float>(g_ped.b, 0x6C4) == 0.5f);
        assert(Get<float>(g_matrix.b, 0x30) == 11.0f);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x157);
        task.m_updatePedPos = 1;
        Put<float>(g_matrix.b, 0x30, 5.0f);
        Put<float>(g_matrix.b, 0x34, 6.0f);
        Put<float>(g_info.b, 0x4, 5.0f); // steering: zero delta
        Put<float>(g_info.b, 0x8, 6.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_mulCalls == 0);
        assert(Get<float>(g_matrix.b, 0x30) == 5.0f &&
               Get<float>(g_matrix.b, 0x34) == 6.0f);
        task.m_pAnim = nullptr;
    }

    // Task timer out of time: stand-up blend + updatePedPos.
    // Stopped timer restarts its start time first (quirk).
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x159);
        SetAnimId(g_anim2.b, 0x158);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 5000; // now = 10000
        assert(!task.ProcessPed(Ped()));
        assert(g_deleteCbCalls == 1 && g_blendAnim == 0x158 &&
               g_blendDelta == 1000.0f);
        assert(task.m_updatePedPos == 1);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x159);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_bIsStopped = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 5000;
        SeedForRoll(1000.0f, 0, 980);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0); // restarted: not out of time
        assert(task.m_taskTimer.m_bIsStopped == 0 &&
               task.m_taskTimer.m_iStartTime ==
                   static_cast<int32>(timeInMilliseconds));
        task.m_pAnim = nullptr;
    }
    // Timer out but already standing: no re-blend.
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x158);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 5000;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0 && g_deleteCbCalls == 0);
        task.m_pAnim = nullptr;
    }

    // IK tail, seated loop: already looking -> no roll/find.
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x159);
        g_looking = 1;
        assert(!task.ProcessPed(Ped()));
        assert(g_isLookingCalls == 1 && g_groupCalls == 0 &&
               g_lookAtCalls == 0 && g_abortLookCalls == 0);
        task.m_pAnim = nullptr;
    }
    // Roll high but no interior group / no closest info.
    for (bool noGroup : {true, false}) {
        ResetFakes();
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x159);
        if (noGroup)
            g_groupResult = nullptr;
        else
            g_findInfoResult = nullptr;
        SeedForRoll(1000.0f, 981, 999);
        assert(!task.ProcessPed(Ped()));
        assert(g_groupCalls == 1);
        assert(g_findCalls == (noGroup ? 0 : 1));
        assert(g_lookAtCalls == 0);
        task.m_pAnim = nullptr;
    }
    // Roll high, info found: LookAt with the recorded values;
    // FindClosest return value ignored (fake returns 0).
    ResetFakes();
    {
        Task task(0, Info(), 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x159);
        Put<float>(g_matrix.b, 0x30, 5.0f);
        Put<float>(g_matrix.b, 0x34, 6.0f);
        Put<float>(g_matrix.b, 0x38, 7.0f);
        g_findReturn = 0;
        SeedForRoll(1000.0f, 981, 999);
        assert(!task.ProcessPed(Ped()));
        assert(g_findCalls == 1 && g_findGroup == g_group.b &&
               g_findType == 0 && g_findMaxDist == 10.0f &&
               g_findPos.x == 5.0f && g_findPos.y == 6.0f &&
               g_findPos.z == 7.0f);
        assert(g_lookAtCalls == 1);
        assert(std::strcmp(g_lookAtName, "TaskSitInChair") == 0);
        assert(g_lookAtPed == g_ped.b && g_lookAtEntity == nullptr);
        assert(g_lookAtA >= 10000 && g_lookAtA <= 19999);
        assert(g_lookAtB == -1);
        assert(g_lookAtPos == g_info2.b + 0x4);
        assert(g_lookAtC == 0 && g_lookAtD == 0.25f &&
               g_lookAtE == 500 && g_lookAtF == 3 &&
               g_lookAtG == 0);
        assert(g_abortLookCalls == 0);
        task.m_pAnim = nullptr;
    }

    std::printf("test_task_interior_sit_in_chair OK\n");
    return 0;
}
