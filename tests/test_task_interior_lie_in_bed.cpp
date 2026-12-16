// Host tests for CTaskInteriorLieInBed
// (source/game/Task/TaskInteriorLieInBed.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), base / not-yet-reversed ones with weak inert
// stubs in collision_stubs.cpp are strong. No libc/libm/std::
// or vtable/typeinfo stubs for this class.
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

#include "game/Task/TaskInteriorLieInBed.h"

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

Raw g_ped, g_matrix, g_clump, g_anim, g_anim2, g_info, g_ped538;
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
    for (Raw* r : {&g_ped, &g_matrix, &g_clump, &g_anim, &g_anim2,
                   &g_info, &g_ped538})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x18, g_matrix.b); // matrix
    Put<void*>(g_ped.b, 0x20, g_clump.b);  // clump
    Put<void*>(g_ped.b, 0x538, g_ped538.b);
    Put<uint16>(g_ped538.b, 0x3E4, 0x7777); // sentinel
    Put<uint8>(g_ped538.b, 0x3E6, 0x55);
    // Identity basis in the matrix.
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
}
using Task = CTaskInteriorLieInBed;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
InteriorInfo_t* Info() {
    return reinterpret_cast<InteriorInfo_t*>(g_info.b);
}
void SetAnimId(void* anim, int16 id) { Put<int16>(anim, 0x44, id); }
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
__attribute__((weak)) Vec3 bedLAnimOffset
    asm("_ZN13CCarEnterExit23ms_vecPedBedLAnimOffsetE") = {1, 2, 3};
__attribute__((weak)) Vec3 bedRAnimOffset
    asm("_ZN13CCarEnterExit23ms_vecPedBedRAnimOffsetE") = {4, 5, 6};
// Not defined in the repo yet (weak inert in collision_stubs):
// strong here.
char interiorMan[64] asm("g_interiorMan");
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
    // Ctor left/right, Clone quirk, GetTaskType, padding.
    ResetFakes();
    {
        Task* task = new Task(5000, Info(), 0, 1);
        assert(task->GetTaskType() == 1406);
        assert(task->m_duration == 5000 &&
               task->m_pInteriorInfo == Info() &&
               task->m_doInstantly == 1 &&
               task->m_animOffset == 0x151);
        assert(task->m_pAnim == nullptr &&
               static_cast<int32>(task->m_prevAnimId) == -1);
        assert(task->m_taskTimer.m_iStartTime == 0 &&
               task->m_taskTimer.m_iDuration == 0 &&
               task->m_taskTimer.m_bIsActive == 0 &&
               task->m_taskTimer.m_bIsStopped == 0);
        assert(!task->m_updatePedPos && !task->m_taskFinished &&
               !task->m_taskAborting);
        // m_rightHandSide (+0x20) is NOT stored by the ctor:
        // poison survives, as do all padding bytes.
        for (int i : {0x14, 0x17, 0x20, 0x22, 0x27, 0x3E, 0x3F,
                      0x43})
            assert(Get<uint8>(task, i) == 0xAB);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);
        // Clone reads the untouched 0xAB byte as
        // rightHandSide, so the clone flips to the right side
        // even though the original is left (quirk).
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_duration == 5000 &&
               clone->m_pInteriorInfo == Info() &&
               clone->m_doInstantly == 1 &&
               clone->m_animOffset == 0x154);
        assert(clone->m_pAnim == nullptr && !clone->m_taskFinished);
        delete clone;
        // With the byte cleared by hand the clone stays left.
        task->m_rightHandSide = 0;
        clone = static_cast<Task*>(task->Clone());
        assert(clone->m_animOffset == 0x151);
        delete clone;
        assert(g_deleteCalls == 2 && g_deleteCbCalls == 0);
        delete task;
        assert(g_deleteCalls == 3);
    }
    ResetFakes();
    {
        Task task(0, Info(), 1, 0); // right side
        assert(task.m_animOffset == 0x154 && task.m_doInstantly == 0);
    }

    // Dtor: live anim gets DefaultAnimCB via SetDeleteCallback,
    // m_pAnim not nulled (quirk).
    ResetFakes();
    {
        alignas(Task) char buf[sizeof(Task)];
        Task* task = ::new (buf) Task(0, Info(), 0, 0);
        task->m_pAnim = Anim();
        task->~Task();
        assert(g_deleteCbCalls == 1 && g_deleteCbAnim == g_anim.b &&
               g_deleteCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_deleteCbData == nullptr);
        assert(task->m_pAnim == Anim());
        assert(g_baseDtorCalls == 1 && g_finishCalls == 0);
    }

    // MakeAbortable: priority 2 vs others.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 4.0f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_deleteCbCalls == 1 && task.m_pAnim == nullptr);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 1 &&
               Get<uint8>(g_ped538.b, 0x3E6) == 0);
        assert(task.MakeAbortable(Ped(), 2, nullptr)); // no anim
        assert(g_deleteCbCalls == 1);
        for (int32 priority : {0, 1, 3, -1}) {
            task.m_taskAborting = 0;
            task.m_pAnim = Anim();
            Put<uint16>(g_ped538.b, 0x3E4, 0x7777);
            assert(!task.MakeAbortable(Ped(), priority, nullptr));
            assert(task.m_taskAborting == 1);
            assert(task.m_pAnim == Anim());
            assert(Get<uint16>(g_ped538.b, 0x3E4) == 0x7777);
        }
        task.m_pAnim = nullptr;
    }

    // FinishAnimCB variants (base 0x151, loop 0x152, get-up
    // 0x153).
    for (int16 id : {int16(0x153), int16(0x151), int16(0x152)}) {
        for (uint8 aborting : {uint8(0), uint8(1)}) {
            ResetFakes();
            Task task(0, Info(), 0, 0);
            task.m_pAnim = Anim();
            task.m_taskAborting = aborting;
            SetAnimId(g_anim.b, id);
            Put<float>(g_anim.b, 0x34, 4.0f);
            Task::FinishAnimCB(Anim(), &task);
            assert(static_cast<int32>(task.m_prevAnimId) == id);
            assert(task.m_pAnim == nullptr);
            const bool finishes =
                id == 0x153 || (aborting && id == 0x151);
            assert(task.m_taskFinished == (finishes ? 1 : 0));
            assert(Get<float>(g_anim.b, 0x34) ==
                   (finishes ? -1000.0f : 4.0f));
        }
    }

    // ProcessPed finished, get-up association gone: true and
    // ped+0x538 fields written; present: falls through.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_taskFinished = 1;
        assert(task.ProcessPed(Ped()));
        assert(g_moveStateCalls == 1 && g_moveState == 1);
        assert(g_assocCalls == 1 && g_assocAnim == 0x153);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 1 &&
               Get<uint8>(g_ped538.b, 0x3E6) == 0);
        assert(g_blendCalls == 0 && g_animsLoadedCalls == 0);
    }
    ResetFakes();
    {
        Task task(0, Info(), 1, 0); // right: get-up 0x156
        task.m_taskFinished = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x156);
        g_assocResult = g_anim.b;
        assert(!task.ProcessPed(Ped()));
        assert(g_assocAnim == 0x156 && g_blendCalls == 0);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 0x7777);
        task.m_pAnim = nullptr;
    }

    // Aborting: anims not loaded -> true + ped538 write;
    // loop anim -> get-up blend; get-up anim -> +0x3C = 3.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_taskAborting = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x152);
        g_animsLoaded = 0;
        assert(task.ProcessPed(Ped()));
        assert(g_animsLoadedCalls == 1 && g_animsLoadedArg == 0);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 1 &&
               Get<uint8>(g_ped538.b, 0x3E6) == 0);
        g_animsLoaded = 1;
        SetAnimId(g_anim2.b, 0x153);
        assert(!task.ProcessPed(Ped()));
        assert(g_deleteCbCalls == 1 && g_deleteCbAnim == g_anim.b);
        assert(g_blendCalls == 1 && g_blendClump == g_clump.b &&
               g_blendGroup == 0x54 && g_blendAnim == 0x153 &&
               g_blendDelta == 1000.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim2.b));
        assert(g_finishCalls == 1 && g_finishAnim == g_anim2.b &&
               g_finishFn ==
                   reinterpret_cast<void*>(&Task::FinishAnimCB) &&
               g_finishData == &task);
        assert(task.m_updatePedPos == 1);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_taskAborting = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x153);
        assert(!task.ProcessPed(Ped()));
        assert(Get<float>(g_anim.b, 0x3C) == 3.0f);
        assert(g_blendCalls == 0);
        task.m_pAnim = nullptr;
    }

    // No-anim paths.
    ResetFakes();
    {
        Task task(5000, Info(), 0, 0);
        g_animsLoaded = 0;
        assert(!task.ProcessPed(Ped()));
        assert(g_animsLoadedCalls == 1 && g_animsLoadedArg == 0 &&
               g_blendCalls == 0);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 0x7777);
    }
    ResetFakes();
    {
        Task task(5000, Info(), 0, 0); // prev -1, not instant
        assert(!task.ProcessPed(Ped()));
        assert(g_blendGroup == 0x54 && g_blendAnim == 0x151 &&
               g_blendDelta == 4.0f);
        assert(task.m_taskTimer.m_bIsActive == 0 &&
               task.m_updatePedPos == 0);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 0 &&
               Get<uint8>(g_ped538.b, 0x3E6) == 0);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(5000, Info(), 0, 1); // instant: timer + loop
        task.m_taskTimer.m_bIsStopped = 1; // Start keeps it
        assert(!task.ProcessPed(Ped()));
        assert(g_blendAnim == 0x152 && g_blendDelta == 1000.0f);
        assert(task.m_taskTimer.m_bIsActive == 1 &&
               task.m_taskTimer.m_bIsStopped == 1 &&
               task.m_taskTimer.m_iStartTime ==
                   static_cast<int32>(timeInMilliseconds) &&
               task.m_taskTimer.m_iDuration == 5000 &&
               task.m_updatePedPos == 1);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 0);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(-1, Info(), 1, 0); // right, prev base, dur < 0
        task.m_prevAnimId = static_cast<AnimationId>(0x154);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendAnim == 0x155 && g_blendDelta == 1000.0f);
        assert(task.m_taskTimer.m_bIsActive == 0 &&
               task.m_updatePedPos == 1);
        // ped538 untouched on the prev == base path.
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 0x7777);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0, 0); // prev loop: nothing
        task.m_prevAnimId = static_cast<AnimationId>(0x152);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0);
        assert(Get<uint16>(g_ped538.b, 0x3E4) == 0x7777);
    }

    // UpdatePedPos: left loop uses matrix * bedL offset and
    // flips heading by pi; right get-up uses bedR, no flip;
    // other anim keeps x/y. z preserved throughout.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        task.m_updatePedPos = 1;
        SetAnimId(g_anim.b, 0x152);
        Put<float>(g_matrix.b, 0x30, 5.0f);
        Put<float>(g_matrix.b, 0x34, 6.0f);
        Put<float>(g_matrix.b, 0x38, 7.0f);
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        bedLAnimOffset = {1, 2, 3};
        assert(!task.ProcessPed(Ped()));
        assert(g_mulCalls == 1 && g_mulMatrix == g_matrix.b &&
               g_mulVec.x == 1.0f && g_mulVec.y == 2.0f &&
               g_mulVec.z == 3.0f);
        assert(Get<float>(g_matrix.b, 0x30) == 11.0f);
        assert(Get<float>(g_matrix.b, 0x34) == 22.0f);
        assert(Get<float>(g_matrix.b, 0x38) == 7.0f);
        assert(task.m_updatePedPos == 0);
        const float expected = (0.5f + 3.1415927410125732f) * 2.0f;
        assert(Near(Get<float>(g_ped.b, 0x6C4), expected));
        assert(Near(Get<float>(g_ped.b, 0x6C8), expected));
        assert(g_rotateCalls == 1 && g_rotateMatrix == g_matrix.b &&
               Near(g_rotateAngle, expected));
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 1, 0);
        task.m_pAnim = Anim();
        task.m_updatePedPos = 1;
        SetAnimId(g_anim.b, 0x156); // right get-up
        Put<float>(g_matrix.b, 0x38, 7.0f);
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        bedRAnimOffset = {4, 5, 6};
        assert(!task.ProcessPed(Ped()));
        assert(g_mulCalls == 1 && g_mulVec.x == 4.0f &&
               g_mulVec.y == 5.0f && g_mulVec.z == 6.0f);
        assert(Get<float>(g_matrix.b, 0x30) == 14.0f);
        assert(Get<float>(g_matrix.b, 0x34) == 25.0f);
        assert(Get<float>(g_matrix.b, 0x38) == 7.0f);
        assert(g_limitCalls == 0 && g_rotateCalls == 0);
        assert(Get<float>(g_ped.b, 0x6C4) == 0.5f);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        task.m_updatePedPos = 1;
        SetAnimId(g_anim.b, 0x151); // base: keep x/y, final block
        Put<float>(g_matrix.b, 0x30, 5.0f);
        Put<float>(g_matrix.b, 0x34, 6.0f);
        Put<float>(g_matrix.b, 0x38, 7.0f);
        Put<float>(g_info.b, 0x04, 5.0f);
        Put<float>(g_info.b, 0x08, 6.0f);
        Put<float>(g_info.b, 0x0C, 8.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_mulCalls == 0);
        assert(Get<float>(g_matrix.b, 0x30) == 5.0f &&
               Get<float>(g_matrix.b, 0x34) == 6.0f &&
               Get<float>(g_matrix.b, 0x38) == 7.0f);
        assert(task.m_updatePedPos == 0);
        task.m_pAnim = nullptr;
    }
    // No matrix, left loop: null matrix passed to operator*,
    // position written to ped+0x08, heading copy at ped+0x14.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        task.m_updatePedPos = 1;
        SetAnimId(g_anim.b, 0x152);
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<float>(g_ped.b, 0x10, 7.0f); // pos z
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        bedLAnimOffset = {1, 2, 3};
        assert(!task.ProcessPed(Ped()));
        assert(g_mulCalls == 1 && g_mulMatrix == nullptr);
        assert(Get<float>(g_ped.b, 0x08) == 11.0f);
        assert(Get<float>(g_ped.b, 0x0C) == 22.0f);
        assert(Get<float>(g_ped.b, 0x10) == 7.0f);
        const float expected = (0.5f + 3.1415927410125732f) * 2.0f;
        assert(g_rotateCalls == 0);
        assert(Near(Get<float>(g_ped.b, 0x14), expected));
        task.m_pAnim = nullptr;
    }

    // Task timer out of time: get-up blend (unless already
    // getting up); stopped timer restarts instead.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x152);
        SetAnimId(g_anim2.b, 0x153);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 100;
        assert(!task.ProcessPed(Ped()));
        assert(g_deleteCbCalls == 1 && g_blendAnim == 0x153 &&
               g_blendDelta == 1000.0f && task.m_updatePedPos == 1);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x153);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 100;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x152);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_bIsStopped = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 100;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0);
        assert(task.m_taskTimer.m_bIsStopped == 0 &&
               task.m_taskTimer.m_iStartTime ==
                   static_cast<int32>(timeInMilliseconds));
        task.m_pAnim = nullptr;
    }

    // Final base-anim block: capped move speed toward the
    // interior info, desired heading only.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x151);
        Put<float>(g_info.b, 0x04, 3.0f); // pos
        Put<float>(g_info.b, 0x08, 4.0f);
        Put<float>(g_info.b, 0x0C, 0.0f);
        Put<float>(g_info.b, 0x10, 0.5f); // dir
        Put<float>(g_info.b, 0x14, -0.5f);
        Put<float>(g_ped.b, 0x6C4, 9.0f);
        assert(!task.ProcessPed(Ped()));
        // delta (3,4,0)/5 capped to 0.02, identity basis.
        assert(Near(Get<float>(g_ped.b, 0x634), 0.012f));
        assert(Near(Get<float>(g_ped.b, 0x638), 0.016f));
        assert(g_angleCalls == 1 && g_angleArgs[0] == 0.5f &&
               g_angleArgs[1] == -0.5f && g_angleArgs[2] == 0.0f &&
               g_angleArgs[3] == 0.0f);
        assert(Near(Get<float>(g_ped.b, 0x6C8), 2.5f));
        assert(Get<float>(g_ped.b, 0x6C4) == 9.0f); // untouched
        task.m_pAnim = nullptr;
    }
    // Aborting base anim: blend delta -8, then final block;
    // AreAnimsLoaded checked once (anim present).
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_taskAborting = 1;
        task.m_pAnim = Anim();
        SetAnimId(g_anim.b, 0x151);
        Put<float>(g_info.b, 0x0C, 1.0f);
        assert(!task.ProcessPed(Ped()));
        assert(Get<float>(g_anim.b, 0x34) == -8.0f);
        assert(g_animsLoadedCalls == 1 && g_animsLoadedArg == 0);
        task.m_pAnim = nullptr;
    }
    // Aborting with no anim: AreAnimsLoaded checked twice
    // (aborting path + no-anim path), quirk.
    ResetFakes();
    {
        Task task(0, Info(), 0, 0);
        task.m_taskAborting = 1;
        task.m_prevAnimId = static_cast<AnimationId>(0x152);
        assert(!task.ProcessPed(Ped()));
        assert(g_animsLoadedCalls == 2 && g_blendCalls == 0);
    }

    std::printf("all tests passed\n");
    return 0;
}
