// Host tests for CTaskSimpleGoTo
// (source/game/Task/TaskSimpleGoTo.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front, out-of-line), the not-yet-reversed
// base slots / FindPlayerPed / CTask allocation (which have
// weak inert stubs in collision_stubs.cpp) are strong and
// live only here. No libc/libm/std:: or global new/delete,
// vtable or typeinfo stubs; the vptr is never asserted.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleGoTo.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
        }                                                               \
    } while (0)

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
const float kNaN = std::numeric_limits<float>::quiet_NaN();

enum {
    kGetPad = 1, kOnScreen, kGetLookAtEntity, kGetTaskSecondary,
    kFindPlayer, kParentType, kNormalise, kLookAt, kIsLooking,
    kAbortLookAt,
};
std::vector<int> g_log;

Raw g_ped, g_matrix, g_pad, g_intelligence, g_parent;
void* g_parentVtable[16];
int32 g_parentTypes[4] = {900, 900, 900, 900};
int g_parentTypeCalls = 0;
int32 FakeParentType(const void*) {
    g_log.push_back(kParentType);
    return g_parentTypes[g_parentTypeCalls++ & 3];
}

uint8 g_onScreen = 1;
void* g_lookAtEntity = nullptr;
void* g_secondary = nullptr;
const void* g_secondaryThis = nullptr;
int32 g_secondarySlot = -1;
void* g_player = nullptr;
int32 g_findPlayerId = 0;
uint8 g_isLooking = 1;
int32 g_abortTime = -1;

struct LookAtArgs {
    void* ik = nullptr;
    std::string name;
    void* ped = nullptr;
    void* entity = nullptr;
    int32 duration = 0, boneTag = 0;
    CVector offset{};
    uint8 keepHeadStill = 0xFF, force = 0xFF;
    float speed = 0;
    int32 blendTime = 0, priority = 0;
};
LookAtArgs g_lookAt;
int g_lookAtCalls = 0;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleGoTo;

void SetupPed(CVector pos, bool withMatrix = true) {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_pad.b, 0, sizeof(g_pad.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    if (withMatrix) {
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<CVector>(g_matrix.b, 0x30, pos);
        // Forward vector (matrix+0x10): +y by default.
        Put<CVector>(g_matrix.b, 0x10, CVector(0, 1, 0));
    } else {
        Put<CVector>(g_ped.b, 0x08, pos);
    }
}
void ResetFakes() {
    g_log.clear();
    g_onScreen = 1;
    g_lookAtEntity = nullptr;
    g_secondary = nullptr;
    g_secondaryThis = nullptr;
    g_secondarySlot = -1;
    g_player = nullptr;
    g_isLooking = 1;
    g_abortTime = -1;
    g_lookAt = LookAtArgs{};
    g_lookAtCalls = 0;
    g_parentTypeCalls = 0;
    g_parentTypes[0] = g_parentTypes[1] = 900;
    SetupPed(CVector(0, 0, 0));
}

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x08, nullptr); // m_pParent
}
__attribute__((weak)) void StubTaskSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubTaskSimpleDtor(void*) {}
__attribute__((weak)) void StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
__attribute__((weak)) void StubGetSubTask(const void*) {}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return true;
}
__attribute__((weak)) bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubSetPedPosition(void*, void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    g_log.push_back(kNormalise);
    CVector& v = *static_cast<CVector*>(self);
    const float magSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (magSq <= 0.0f) {
        v.x = 1.0f; // original zero-length quirk
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}
__attribute__((weak)) void* StubGetPad(int32 pad)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32 pad) {
    g_log.push_back(kGetPad);
    CHECK(pad == 0);
    return g_pad.b;
}
__attribute__((weak)) uint8 StubGetIsOnScreen(void*)
    asm("_ZN7CEntity13GetIsOnScreenEv");
__attribute__((weak)) uint8 StubGetIsOnScreen(void*) {
    g_log.push_back(kOnScreen);
    return g_onScreen;
}
__attribute__((weak)) void* StubGetLookAtEntity(void*, void*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
__attribute__((weak)) void* StubGetLookAtEntity(void*, void*) {
    g_log.push_back(kGetLookAtEntity);
    return g_lookAtEntity;
}
__attribute__((weak)) void StubLookAt(void* ik, const char* name,
                                      void* ped, void* entity,
                                      int32 duration,
                                      int32 boneTag,
                                      CVector* offset,
                                      uint8 keepHeadStill,
                                      float speed, int32 blendTime,
                                      int32 priority, uint8 force)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityii"
        "P5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void* ik, const char* name,
                                      void* ped, void* entity,
                                      int32 duration,
                                      int32 boneTag,
                                      CVector* offset,
                                      uint8 keepHeadStill,
                                      float speed, int32 blendTime,
                                      int32 priority, uint8 force) {
    g_log.push_back(kLookAt);
    ++g_lookAtCalls;
    g_lookAt = LookAtArgs{ik, name, ped, entity, duration, boneTag,
                          *offset, keepHeadStill, force, speed,
                          blendTime, priority};
}
__attribute__((weak)) uint8 StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIsLooking(void*, void*) {
    g_log.push_back(kIsLooking);
    return g_isLooking;
}
__attribute__((weak)) void StubAbortLookAt(void*, void*,
                                           int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLookAt(void*, void*,
                                           int32 time) {
    g_log.push_back(kAbortLookAt);
    g_abortTime = time;
}
__attribute__((weak)) void* StubGetTaskSecondary(const void* self,
                                                 int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetTaskSecondary(const void* self,
                                                 int32 slot) {
    g_log.push_back(kGetTaskSecondary);
    g_secondaryThis = self;
    g_secondarySlot = slot;
    return g_secondary;
}
} // extern "C"

// --- strong stubs (not yet reversed / bodiless base) ------------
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
void* StubFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 id) {
    g_log.push_back(kFindPlayer);
    g_findPlayerId = id;
    return g_player;
}
void* StubClone(const void*) asm("_ZNK5CTask5CloneEv");
void* StubClone(const void*) { return nullptr; }
int32 StubGetTaskType(const void*) asm("_ZNK5CTask11GetTaskTypeEv");
int32 StubGetTaskType(const void*) { return 0; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN5CTask13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
bool StubProcessPed(void*, void*)
    asm("_ZN11CTaskSimple10ProcessPedEP4CPed");
bool StubProcessPed(void*, void*) { return false; }
} // extern "C"

} // namespace

__attribute__((weak)) alignas(16) char ikChainMan[0x100]
    asm("g_ikChainMan");
// Runtime value BELUM TERBUKTI; tests drive it explicitly.
float pedIkDiffDot asm("_ZL14g_PedIkDiffDot") = 0.5f;

int main() {
    for (auto& slot : g_parentVtable) slot = nullptr;
    g_parentVtable[5] = reinterpret_cast<void*>(&FakeParentType);
    std::memset(g_parent.b, 0, sizeof(g_parent.b));
    Put<void*>(g_parent.b, 0, g_parentVtable);

    // Ctor / static radius / poison quirks.
    ResetFakes();
    CHECK(Near(Task::ms_fTargetRadius, 0.5f));
    {
        Task* task = new Task(6, CVector(3, 4, 5), 0.25f);
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(task->m_pParent == nullptr);
        CHECK(task->m_nMoveState == 6);
        CHECK(Near(task->m_vecTarget.x, 3) &&
              Near(task->m_vecTarget.y, 4) &&
              Near(task->m_vecTarget.z, 5));
        CHECK(Near(task->m_fRadius, 0.25f));
        CHECK(task->m_nFlags == 0x80); // poison 0xAB & 0xC0
        // Bytes 0x25..0x27 untouched by the ctor.
        CHECK(Get<uint8>(task, 0x25) == 0xAB);
        CHECK(Get<uint8>(task, 0x27) == 0xAB);
        delete task;
        CHECK(g_deleteCalls == 1);
    }

    // HasCircledTarget: quadrant accumulation, matrix and
    // no-matrix positions, upper flag bits preserved.
    ResetFakes();
    {
        Task task(4, CVector(10, 10, 0), 0.5f);
        task.m_nFlags = 0xC0;
        SetupPed(CVector(0, 0, 0)); // x<, y<
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0xC5);
        SetupPed(CVector(20, 20, 0)); // x>, y>
        CHECK(task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0xCF);
        // Exact equality sets neither bit.
        task.m_nFlags = 0;
        SetupPed(CVector(10, 10, 0));
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0);
        // No-matrix position path.
        SetupPed(CVector(0, 20, 0), false);
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0x09);
    }
    // HasCircledTarget: z gate, bit-6 skip, NaN shapes.
    ResetFakes();
    {
        Task task(4, CVector(10, 10, 0), 0.5f);
        task.m_nFlags = 0;
        SetupPed(CVector(0, 0, 2.0f)); // |dz| >= 2 blocks
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0); // no bits added
        SetupPed(CVector(0, 0, -2.0f));
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0);
        SetupPed(CVector(0, 0, 1.999f));
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0x05);
        // Ped flag bit 6 skips the z check entirely.
        task.m_nFlags = 0;
        SetupPed(CVector(20, 20, 100.0f));
        Put<uint8>(g_ped.b, 0x590, 0x40);
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0x0A);
        // NaN x/y set the low bit of each pair; NaN z does
        // not block.
        task.m_nFlags = 0;
        SetupPed(CVector(kNaN, kNaN, kNaN));
        CHECK(!task.HasCircledTarget(Ped()));
        CHECK(task.m_nFlags == 0x05);
    }

    // SetUpIK success: exact args, order, latch.
    ResetFakes();
    pedIkDiffDot = 0.5f;
    {
        Task task(4, CVector(10, 0, 0), 0.5f);
        task.m_nFlags = 0xC0;
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 1);
        CHECK(g_lookAt.name == "TaskGoTo");
        CHECK(g_lookAt.ped == g_ped.b);
        CHECK(g_lookAt.entity == nullptr);
        CHECK(g_lookAt.duration == 5000);
        CHECK(g_lookAt.boneTag == -1);
        CHECK(Near(g_lookAt.offset.x, 12.0f));
        CHECK(Near(g_lookAt.offset.y, 0.0f));
        CHECK(Near(g_lookAt.offset.z, 0.61f));
        CHECK(g_lookAt.keepHeadStill == 0);
        CHECK(Near(g_lookAt.speed, 0.25f));
        CHECK(g_lookAt.blendTime == 500);
        CHECK(g_lookAt.priority == 3);
        CHECK(g_lookAt.force == 0);
        CHECK(task.m_nFlags == 0xD0); // latch set, rest kept
        CHECK(g_secondaryThis ==
              static_cast<const void*>(g_intelligence.b + 8));
        CHECK(g_secondarySlot == 5);
        CHECK(g_findPlayerId == -1);
        CHECK((g_log == std::vector<int>{kGetPad, kOnScreen,
                                          kGetLookAtEntity,
                                          kGetTaskSecondary,
                                          kFindPlayer, kNormalise,
                                          kLookAt}));
        // Second call early-returns on the latch (after the
        // on-screen check, before GetLookAtEntity).
        g_log.clear();
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 1);
        CHECK((g_log == std::vector<int>{kGetPad, kOnScreen}));
    }

    // SetUpIK early returns, in original check order.
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f);
        task.m_nFlags = 0;
        g_onScreen = 2; // bit 0 clear: off screen (quirk)
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        CHECK((g_log == std::vector<int>{kGetPad, kOnScreen}));
        g_onScreen = 3; // bit 0 set: on screen
        g_lookAtEntity = g_ped.b;
        g_log.clear();
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        CHECK(g_log.back() == kGetLookAtEntity);
        g_lookAtEntity = nullptr;
        g_secondary = g_ped.b;
        g_log.clear();
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        CHECK(g_log.back() == kGetTaskSecondary);
        g_secondary = nullptr;
        // Player ped with controls enabled: no look. With
        // controls disabled (pad+0x110 != 0): proceeds.
        g_player = g_ped.b;
        Put<uint16>(g_pad.b, 0x110, 0);
        g_log.clear();
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        CHECK(g_log.back() == kFindPlayer);
        Put<uint16>(g_pad.b, 0x110, 1);
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 1);
    }
    // Parent task types 917/939 block; GetTaskType is called
    // twice when the first answer is not 917.
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f);
        task.m_nFlags = 0;
        task.m_pParent = reinterpret_cast<CTask*>(g_parent.b);
        g_parentTypes[0] = 917;
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        CHECK(g_parentTypeCalls == 1);
        g_parentTypeCalls = 0;
        g_parentTypes[0] = 900;
        g_parentTypes[1] = 939;
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        CHECK(g_parentTypeCalls == 2);
        g_parentTypeCalls = 0;
        g_parentTypes[0] = g_parentTypes[1] = 900;
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 1);
        CHECK(g_parentTypeCalls == 2);
    }
    // Distance/dot gates and NaN shapes.
    ResetFakes();
    {
        Task nearTask(4, CVector(3, 0, 0), 0.5f); // dist == 3
        nearTask.m_nFlags = 0;
        nearTask.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        Task nanTask(4, CVector(kNaN, 0, 0), 0.5f);
        nanTask.m_nFlags = 0;
        nanTask.SetUpIK(Ped()); // NaN distance returns
        CHECK(g_lookAtCalls == 0);
        // Forward aligned with dir: dot 1 >= 0.5 blocks.
        Task task(4, CVector(10, 0, 0), 0.5f);
        task.m_nFlags = 0;
        Put<CVector>(g_matrix.b, 0x10, CVector(1, 0, 0));
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 0);
        CHECK(!(task.m_nFlags & 0x10));
        // NaN forward: dot NaN proceeds to LookAt.
        Put<CVector>(g_matrix.b, 0x10, CVector(kNaN, 0, 0));
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 1);
        CHECK(task.m_nFlags & 0x10);
    }
    // Look position anchors: x/y on target, z on ped.
    ResetFakes();
    {
        SetupPed(CVector(0, 0, 10));
        Task task(4, CVector(0, 0, 20), 0.5f); // dir = +z
        task.m_nFlags = 0;
        task.SetUpIK(Ped());
        CHECK(g_lookAtCalls == 1);
        CHECK(Near(g_lookAt.offset.x, 0.0f));
        CHECK(Near(g_lookAt.offset.y, 0.0f));
        CHECK(Near(g_lookAt.offset.z, 10.0f + 2.0f + 0.61f));
    }

    // QuitIK: latch gate, IsLooking gate, latch never cleared.
    ResetFakes();
    {
        Task task(4, CVector(10, 0, 0), 0.5f);
        task.m_nFlags = 0;
        task.QuitIK(Ped());
        CHECK(g_log.empty());
        task.m_nFlags = 0x10;
        g_isLooking = 0;
        task.QuitIK(Ped());
        CHECK((g_log == std::vector<int>{kIsLooking}));
        CHECK(task.m_nFlags == 0x10);
        g_log.clear();
        g_isLooking = 1;
        task.QuitIK(Ped());
        CHECK((g_log ==
               std::vector<int>{kIsLooking, kAbortLookAt}));
        CHECK(g_abortTime == 250);
        CHECK(task.m_nFlags == 0x10); // quirk: not cleared
    }

    std::printf("test_task_simple_go_to: all checks passed\n");
    return 0;
}
