// Host tests for CTaskComplexJump
// (source/game/Task/TaskComplexJump.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only
// here. No libc/libm/std:: stubs; the InAirAndLand vtable is a
// weak extern in the .cpp and stays null here, so that vtable
// pointer reads as 0x10. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexJump.h"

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

Raw g_ped, g_sub, g_event, g_matrix;
void* g_subVtable[16];
void* g_eventVtable[8];
int g_subType = 210;
bool g_subAbort = true;
int g_subAbortCalls = 0;
int g_eventType = 9;
int g_eventTypeCalls = 0;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    ++g_subAbortCalls;
    return g_subAbort;
}
int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}

std::vector<std::size_t> g_allocSizes;
bool g_inPlayersGroup = false;
int g_inPlayersGroupCalls = 0;
int g_hitHeadCtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<char> g_save;
// Recorded CTaskSimpleClimb ctor arguments.
void* g_climbEnt = nullptr;
float g_climbEdge[3] = {};
float g_climbHeading = 0;
int g_climbSurface = -1, g_climbHeight = -1;
bool g_climbForce = false;

void ResetFakes() {
    g_subType = 210;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_eventType = 9;
    g_eventTypeCalls = 0;
    g_allocSizes.clear();
    g_inPlayersGroup = false;
    g_inPlayersGroupCalls = 0;
    g_hitHeadCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_climbEnt = nullptr;
    g_climbSurface = g_climbHeight = -1;
    g_climbForce = false;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_event.b, 0, sizeof(g_event.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    for (void*& slot : g_eventVtable)
        slot = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
uint64 Flags() { return Get<uint64>(g_ped.b, 0x584); }
void SetFlags(uint64 v) { Put<uint64>(g_ped.b, 0x584, v); }
using Task = CTaskComplexJump;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) float stubMinStretchGrab
    asm("_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE") = 1.4f;
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
// Mirrors the reversed ctor's field writes.
__attribute__((weak)) void StubJumpCtor(void* self, bool force)
    asm("_ZN15CTaskSimpleJumpC1Eb");
__attribute__((weak)) void StubJumpCtor(void* self, bool force) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x28, nullptr);
    Put<uint32>(self, 0x30, 0);
    Put<uint8>(self, 0x34, force ? 1 : 0);
    Put<uint8>(self, 0x35, 0);
    Put<void*>(self, 0x38, nullptr);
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
void StubHitHeadCtor(void* self) asm("_ZN18CTaskSimpleHitHeadC1Ev");
void StubHitHeadCtor(void* self) {
    ++g_hitHeadCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
bool StubInPlayersGroup(const void*)
    asm("_ZN10CPedGroups16IsInPlayersGroupEPK4CPed");
bool StubInPlayersGroup(const void*) {
    ++g_inPlayersGroupCalls;
    return g_inPlayersGroup;
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / ControlSubTask.
    ResetFakes();
    {
        Task* task = new Task(1);
        assert(task->GetTaskType() == 211);
        assert(task->m_nForceClimb == 1);
        assert(!task->m_bUsePlayerLaunchForce);
        assert(task->m_pSubTask == nullptr);
        assert(task->m_pParent == nullptr);
        assert(task->ControlSubTask(Ped()) == nullptr);
        task->m_bUsePlayerLaunchForce = true;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_nForceClimb == 1);
        assert(clone->m_bUsePlayerLaunchForce); // copied after ctor
        SetSub(task);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete clone;
        delete task;
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x20 && g_allocSizes[1] == 0x20);
    }

    // CreateFirstSubTask / CreateSubTask(210): force edge search
    // only when m_nForceClimb == 1; player launch force from the
    // flag (short-circuit) or the players-group query.
    ResetFakes();
    {
        Task* task = new Task(1);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x40);
        assert(Get<uint8>(sub, 0x34) == 1); // force edge search
        assert(Get<uint8>(sub, 0x35) == 0);
        assert(g_inPlayersGroupCalls == 1);
        std::free(sub);
        g_inPlayersGroup = true;
        sub = task->CreateSubTask(210, Ped());
        assert(Get<uint8>(sub, 0x35) == 1);
        std::free(sub);
        task->m_bUsePlayerLaunchForce = true;
        g_inPlayersGroup = false;
        const int calls = g_inPlayersGroupCalls;
        sub = task->CreateSubTask(210, Ped());
        assert(Get<uint8>(sub, 0x35) == 1);
        assert(g_inPlayersGroupCalls == calls); // short-circuit
        std::free(sub);
        delete task;

        task = new Task(-1);
        sub = task->CreateFirstSubTask(Ped());
        assert(Get<uint8>(sub, 0x34) == 0);
        std::free(sub);
        delete task;
    }

    // CreateSubTask: 240 / 500 / 1302 / unknown.
    ResetFakes();
    {
        Task* task = new Task(0);
        CTask* sub = task->CreateSubTask(240, Ped());
        assert(g_allocSizes.back() == 0x20);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10))); // weak vt
        assert(Get<uint8>(sub, 0x18) == 1);
        assert(Get<uint8>(sub, 0x19) == 0);
        assert(Get<uint8>(sub, 0x1A) == 0); // no subtask
        std::free(sub);
        // Previous invalid climb raises byte +0x1A.
        SetSub(task);
        g_subType = 254;
        Put<uint8>(g_sub.b, 0x14, 1); // m_bInvalidClimb
        sub = task->CreateSubTask(240, Ped());
        assert(Get<uint8>(sub, 0x1A) == 1);
        std::free(sub);
        Put<uint8>(g_sub.b, 0x14, 0);
        sub = task->CreateSubTask(240, Ped());
        assert(Get<uint8>(sub, 0x1A) == 0);
        std::free(sub);

        sub = task->CreateSubTask(500, Ped());
        assert(g_allocSizes.back() == 0x20);
        assert(g_hitHeadCtorCalls == 1);
        std::free(sub);

        SetFlags(0xFFFF);
        assert(task->CreateSubTask(1302, Ped()) == nullptr);
        assert(Flags() == 0xFDFF); // only bit 9 cleared
        assert(task->CreateSubTask(999, Ped()) == nullptr);
        assert(Flags() == 0xFDFF);
        delete task;
    }

    // CreateSubTask(254): fallback and climb construction.
    ResetFakes();
    {
        Task* task = new Task(1);
        // No subtask: falls back to InAirAndLand (quirk).
        CTask* sub = task->CreateSubTask(254, Ped());
        assert(Get<uint8>(sub, 0x18) == 1);
        assert(Get<uint8>(sub, 0x1A) == 0);
        std::free(sub);
        // Non-jump subtask: same fallback.
        SetSub(task);
        g_subType = 240;
        sub = task->CreateSubTask(254, Ped());
        assert(Get<uint8>(sub, 0x18) == 1);
        std::free(sub);

        // Jump subtask: edge/heading/surface/climbEnt forwarded;
        // height 3 when edge z - ped z < 1.4, else 1.
        g_subType = 210;
        void* ent = reinterpret_cast<void*>(std::size_t(0x7777));
        Put<void*>(g_sub.b, 0x28, ent);       // m_pClimbEnt
        Put<float>(g_sub.b, 0x10, 1.0f);      // m_vecEdge
        Put<float>(g_sub.b, 0x14, 2.0f);
        Put<float>(g_sub.b, 0x18, 3.0f);
        Put<float>(g_sub.b, 0x1C, 0.5f);      // m_fEdgeHeading
        Put<uint8>(g_sub.b, 0x20, 42);        // m_nEdgeSurfaceType
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x38, 2.0f);   // ped z via matrix
        sub = task->CreateSubTask(254, Ped());
        assert(g_allocSizes.back() == 0x48);
        assert(g_climbEnt == ent);
        assert(g_climbEdge[0] == 1.0f && g_climbEdge[1] == 2.0f &&
               g_climbEdge[2] == 3.0f);
        assert(g_climbHeading == 0.5f);
        assert(g_climbSurface == 42);
        assert(g_climbHeight == 3); // 3.0 - 2.0 = 1.0 < 1.4
        assert(g_climbForce);       // m_nForceClimb == 1
        std::free(sub);
        Put<float>(g_matrix.b, 0x38, 0.0f);
        sub = task->CreateSubTask(254, Ped());
        assert(g_climbHeight == 1); // 3.0 - 0.0 >= 1.4
        std::free(sub);
        // No matrix: ped z read from ped+0x10.
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<float>(g_ped.b, 0x10, 2.5f);
        sub = task->CreateSubTask(254, Ped());
        assert(g_climbHeight == 3); // 3.0 - 2.5 = 0.5 < 1.4
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask transitions and ped flag bits.
    ResetFakes();
    {
        Task* task = new Task(0);
        SetSub(task);
        // Jump, never jumped: terminal, both bits cleared.
        g_subType = 210;
        Put<uint8>(g_sub.b, 0x33, 0); // m_bHasPedJumped
        SetFlags(0xFFFF);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Flags() == 0xF9FF);
        // Jump, head hit: HitHead, bit 10 set.
        Put<uint8>(g_sub.b, 0x33, 1);
        Put<uint8>(g_sub.b, 0x31, 1); // m_bHasHitHead
        SetFlags(0);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_hitHeadCtorCalls == 1);
        assert(Flags() == 0x400);
        std::free(sub);
        // Jump, climb entity: Climb, bit 9 set.
        Put<uint8>(g_sub.b, 0x31, 0);
        Put<void*>(g_sub.b, 0x28,
                   reinterpret_cast<void*>(std::size_t(0x7777)));
        Put<float>(g_sub.b, 0x18, 0.0f);
        SetFlags(0);
        sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x48);
        assert(Flags() == 0x200);
        std::free(sub);
        // m_nForceClimb == -1 forbids climbing: InAirAndLand.
        task->m_nForceClimb = -1;
        SetFlags(0);
        sub = task->CreateNextSubTask(Ped());
        assert(Get<uint8>(sub, 0x18) == 1);
        assert(Flags() == 0x200);
        std::free(sub);
        // No climb entity: InAirAndLand.
        task->m_nForceClimb = 0;
        Put<void*>(g_sub.b, 0x28, nullptr);
        sub = task->CreateNextSubTask(Ped());
        assert(Get<uint8>(sub, 0x18) == 1);
        std::free(sub);
        // Climb finished: land while bit 9 set, terminal once
        // cleared.
        g_subType = 254;
        Put<uint8>(g_sub.b, 0x14, 0);
        SetFlags(0x200);
        sub = task->CreateNextSubTask(Ped());
        assert(sub != nullptr && Get<uint8>(sub, 0x18) == 1);
        assert(Flags() == 0x200); // unchanged on this path
        std::free(sub);
        SetFlags(0);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        // InAirAndLand / HitHead finished: terminal, bit 10
        // cleared by CreateNext, bit 9 by 1302.
        for (int type : {240, 500}) {
            g_subType = type;
            SetFlags(0xFFFF);
            assert(task->CreateNextSubTask(Ped()) == nullptr);
            assert(Flags() == 0xF9FF);
        }
        // Unknown subtask type: nullptr, flags untouched.
        g_subType = 999;
        SetFlags(0xFFFF);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Flags() == 0xFFFF);
        delete task;
    }

    // MakeAbortable.
    ResetFakes();
    {
        Task* task = new Task(0);
        SetSub(task);
        // Damage event shortcut: no forward, bits 9+10 cleared.
        Put<int32>(g_event.b, 0x24, 54);
        Put<uint8>(g_event.b, 0x48, 1);
        Put<uint8>(g_event.b, 0x0D, 1);
        SetFlags(0xFFFF);
        assert(task->MakeAbortable(Ped(), 1, Event()));
        assert(g_subAbortCalls == 0);
        assert(g_eventTypeCalls == 1);
        assert(Flags() == 0xF9FF);
        // Each damage condition failing forwards to the subtask.
        for (int i = 0; i < 3; ++i) {
            Put<int32>(g_event.b, 0x24, i == 0 ? 53 : 54);
            Put<uint8>(g_event.b, 0x48, i == 1 ? 0 : 1);
            Put<uint8>(g_event.b, 0x0D, i == 2 ? 0 : 1);
            g_subAbort = true;
            SetFlags(0xFFFF);
            assert(task->MakeAbortable(Ped(), 1, Event()));
            assert(Flags() == 0xF9FF);
        }
        assert(g_subAbortCalls == 3);
        // Event type 10 shortcut; type queried twice (quirk).
        g_eventType = 10;
        g_eventTypeCalls = 0;
        g_subAbortCalls = 0;
        SetFlags(0xFFFF);
        assert(task->MakeAbortable(Ped(), 1, Event()));
        assert(g_subAbortCalls == 0);
        assert(g_eventTypeCalls == 2);
        assert(Flags() == 0xF9FF);
        // Other priority / null event: straight to subtask;
        // failed abort leaves flags alone.
        g_eventTypeCalls = 0;
        g_subAbort = false;
        SetFlags(0xFFFF);
        assert(!task->MakeAbortable(Ped(), 2, Event()));
        assert(!task->MakeAbortable(Ped(), 1, nullptr));
        assert(g_eventTypeCalls == 0);
        assert(g_subAbortCalls == 2);
        assert(Flags() == 0xFFFF);
        delete task;
    }

    // Serialize: type + m_nForceClimb only (quirk).
    ResetFakes();
    {
        Task* task = new Task(7);
        task->m_bUsePlayerLaunchForce = true;
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 2);
        assert(g_save.size() == 8);
        int32 saved[2];
        std::memcpy(saved, g_save.data(), sizeof(saved));
        assert(saved[0] == 211 && saved[1] == 7);
        assert(g_serializeErrors == 0);
        useDataFence = 0;
        delete task;
    }

    std::printf("all tests passed\n");
    return 0;
}
