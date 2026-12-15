// Host tests for CTaskSimplePlayHandSignalAnim
// (source/game/Task/TaskSimplePlayHandSignalAnim.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition), the
// rest are strong and live only here. No libc/libm/std:: stubs
// (malloc/free/rand are the real ones) and no stub for this
// class's own vtable/typeinfo; the base class CTaskSimpleAnim
// vtable/typeinfo storage is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <utility>
#include <vector>

#include "game/Task/TaskSimplePlayHandSignalAnim.h"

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

using Task = CTaskSimplePlayHandSignalAnim;

Raw g_ped, g_anim, g_assoc;
void* g_handVtable[4];
char g_hierarchy[16];
char g_holding[16];

std::vector<std::size_t> g_taskAllocSizes, g_objectAllocSizes;
std::vector<std::pair<int32, void*>> g_ikCalls; // arm, ped
uint8 g_ikResult[2] = {0, 0};
void* g_holdingResult = nullptr;
struct BlendCall {
    void* clump;
    int32 group, anim;
    float blend;
};
std::vector<BlendCall> g_blends;
struct FinishCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<FinishCall> g_finishCalls;
struct HandCtorCall {
    void* self;
    int32 model;
    void* ped;
    bool isLeft;
};
std::vector<HandCtorCall> g_handCtors;
std::vector<void*> g_worldAdds, g_worldRemoves, g_handDeletes;
std::vector<std::pair<int32, int32>> g_getAssoc;
struct AddAnimCall {
    void* clump;
    void* hierarchy;
    int32 flags;
};
std::vector<AddAnimCall> g_addAnims;
int g_objectNullsQueued = 0;
void** g_removeNullsSlot = nullptr;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
bool g_makeAbortableResult = true;
void* g_makeAbortableArgs[3] = {};
int32 g_makeAbortablePriority = -1;

void FakeHandDelete(void* hand) {
    g_handDeletes.push_back(hand);
    std::free(hand);
}

extern "C" {
extern uint16 nNoTempObjects asm("_ZN7CObject14nNoTempObjectsE");
extern uint8 useDataFence asm("UseDataFence");
extern char finishRunAnimCB[]
    asm("_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv");
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

void ResetFakes() {
    g_taskAllocSizes.clear();
    g_objectAllocSizes.clear();
    g_ikCalls.clear();
    g_ikResult[0] = g_ikResult[1] = 0;
    g_holdingResult = nullptr;
    g_blends.clear();
    g_finishCalls.clear();
    g_handCtors.clear();
    g_worldAdds.clear();
    g_worldRemoves.clear();
    g_handDeletes.clear();
    g_getAssoc.clear();
    g_addAnims.clear();
    g_objectNullsQueued = 0;
    g_removeNullsSlot = nullptr;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_makeAbortableResult = true;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_anim.b, 0, sizeof(g_anim.b));
    std::memset(g_assoc.b, 0, sizeof(g_assoc.b));
    Put<void*>(g_ped.b, 0x20, g_ped.b + 0x800); // ped clump
    Put<void*>(g_assoc.b, 0x18, g_hierarchy);
    nNoTempObjects = 0;
    useDataFence = 0;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
Task* MakeTask(int32 animId = 321, float blend = 2.5f,
               uint8 fat = 0, bool hold = false) {
    return new Task(static_cast<AnimationId>(animId), blend, fat,
                    hold);
}
uint8 Flags(Task* task) { return Get<uint8>(task, 0x18); }
void SetFlags(Task* task, uint8 flags) {
    Put<uint8>(task, 0x18, flags);
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
void PushFence() { PushLoad<uint16>(0xBEEF); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleAnimTypeInfo[32] asm("_ZTI15CTaskSimpleAnim");
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
char ikChainMan[16] asm("g_ikChainMan");
uint16 nNoTempObjectsStorage asm("_ZN7CObject14nNoTempObjectsE");
uint8 useDataFenceStorage asm("UseDataFence");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) uint8 StubIkIsArmPointing(void*, int32 arm,
                                                void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
__attribute__((weak)) uint8 StubIkIsArmPointing(void*, int32 arm,
                                                void* ped) {
    g_ikCalls.emplace_back(arm, ped);
    return g_ikResult[arm];
}
__attribute__((weak)) void* StubGetEntityHolding(void*)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
__attribute__((weak)) void* StubGetEntityHolding(void*) {
    return g_holdingResult;
}
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend) {
    g_blends.push_back({clump, group, anim, blend});
    return g_anim.b;
}
__attribute__((weak)) void* StubGetAnimAssociation(int32 group,
                                                   int32 anim)
    asm("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId");
__attribute__((weak)) void* StubGetAnimAssociation(int32 group,
                                                   int32 anim) {
    g_getAssoc.emplace_back(group, anim);
    return g_assoc.b;
}
__attribute__((weak)) void* StubAddAnimation(void* clump,
                                             void* hierarchy,
                                             int32 flags)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClumpP19CAnimBlendHierarchyi");
__attribute__((weak)) void* StubAddAnimation(void* clump,
                                             void* hierarchy,
                                             int32 flags) {
    g_addAnims.push_back({clump, hierarchy, flags});
    return nullptr;
}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void* StubObjectNew(std::size_t size)
    asm("_ZN7CObjectnwEm");
__attribute__((weak)) void* StubObjectNew(std::size_t size) {
    g_objectAllocSizes.push_back(size);
    if (g_objectNullsQueued > 0) {
        --g_objectNullsQueued;
        return nullptr;
    }
    void* p = std::malloc(size);
    std::memset(p, 0xCD, size);
    return p;
}
__attribute__((weak)) void StubWorldAdd(void* entity)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void StubWorldAdd(void* entity) {
    g_worldAdds.push_back(entity);
}
__attribute__((weak)) void StubWorldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void StubWorldRemove(void* entity) {
    g_worldRemoves.push_back(entity);
    if (g_removeNullsSlot)
        *g_removeNullsSlot = nullptr;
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
    g_taskAllocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event) {
    g_makeAbortableArgs[0] = self;
    g_makeAbortableArgs[1] = ped;
    g_makeAbortableArgs[2] = const_cast<void*>(event);
    g_makeAbortablePriority = priority;
    return g_makeAbortableResult;
}
void StubFinishRunAnimCB(void*, void*)
    asm("_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv");
void StubFinishRunAnimCB(void*, void*) {}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void StubHandObjectCtor(void* self, int32 model, void* ped,
                        bool isLeft)
    asm("_ZN11CHandObjectC1EiP4CPedb");
void StubHandObjectCtor(void* self, int32 model, void* ped,
                        bool isLeft) {
    g_handCtors.push_back({self, model, ped, isLeft});
    if (self) {
        Put<void*>(self, 0, g_handVtable);
        // Distinct fake clump inside the allocation.
        Put<void*>(self, 0x20, static_cast<char*>(self) + 0x100);
    }
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

namespace {
struct BadTask : Task {
    BadTask() : Task(static_cast<AnimationId>(321), 1.0f, 0, false) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    g_handVtable[1] = reinterpret_cast<void*>(&FakeHandDelete);

    // Ctor / Clone / GetTaskType. Poisoned allocation: flag bits
    // 3..7 survive (0xAB & 0xF8 == 0xA8), bit2 = hold argument.
    ResetFakes();
    {
        Task* task = MakeTask(321, 2.5f, 7, true);
        assert(task->GetTaskType() == 425);
        assert(task->m_animId == 321 && task->m_fBlendDelta == 2.5f);
        assert(task->m_useFatHands == true); // 7 normalized to 1
        assert(Get<uint8>(task, 0x24) == 1);
        assert(Flags(task) == 0xAC);
        assert(Get<void*>(task, 0x10) == nullptr); // m_pAnim
        assert(task->m_pLeftHand == nullptr &&
               task->m_pRightHand == nullptr);
        assert(g_taskAllocSizes.size() == 1 &&
               g_taskAllocSizes[0] == 0x38);

        // Clone stores the useFatHands byte raw (quirk).
        Put<uint8>(task, 0x24, 0x5A);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_animId == 321 &&
               clone->m_fBlendDelta == 2.5f);
        assert(Get<uint8>(clone, 0x24) == 0x5A);
        assert(Flags(clone) == 0xAC); // hold copied, poison bits
        assert(clone->m_pLeftHand == nullptr &&
               clone->m_pRightHand == nullptr);
        delete clone;
        delete task;

        Task* plain = MakeTask(-1, 0.0f, 0, false);
        assert(plain->m_useFatHands == false);
        assert(Flags(plain) == 0xA8);
        delete plain;
    }

    // ProcessPed gates.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_ikResult[1] = 1;
        assert(task->ProcessPed(Ped()) == true);
        assert(g_ikCalls.size() == 1 && g_ikCalls[0].first == 1 &&
               g_ikCalls[0].second == g_ped.b);
        assert(g_blends.empty());

        g_ikResult[1] = 0;
        SetFlags(task, Flags(task) | 1); // finished
        assert(task->ProcessPed(Ped()) == true);
        assert(g_blends.empty());

        SetFlags(task, Flags(task) & ~1);
        Put<void*>(task, 0x10, g_anim.b); // m_pAnim set
        assert(task->ProcessPed(Ped()) == false);
        assert(g_blends.empty());
        Put<void*>(task, 0x10, nullptr);

        nNoTempObjects = 149;
        assert(task->ProcessPed(Ped()) == true);
        assert(g_blends.empty());

        nNoTempObjects = 148; // boundary: StartAnim runs
        g_ikResult[0] = 1;    // group 78, left hand only
        assert(task->ProcessPed(Ped()) == false);
        assert(g_blends.size() == 1 && g_blends[0].group == 78);
        assert(task->m_pLeftHand != nullptr &&
               task->m_pRightHand == nullptr);
        delete task; // removes/deletes the hand
        assert(g_handDeletes.size() == 1);
        assert(nNoTempObjects == 148); // +1 in StartAnim, -1 dtor
    }

    // StartAnim group 77: both hands, fat models, random anim.
    ResetFakes();
    {
        std::srand(12345);
        const int32 expectedAnim =
            320 + static_cast<int32>(
                      static_cast<float>(std::rand() & 0xFFFF) *
                      1.52587890625e-05f * 5.0f);
        std::srand(12345);
        Task* task = MakeTask(322, 3.5f, 1, false);
        task->StartAnim(Ped());
        assert(g_blends.size() == 1);
        assert(g_blends[0].clump == g_ped.b + 0x800);
        assert(g_blends[0].group == 77);
        assert(g_blends[0].anim == expectedAnim);
        assert(g_blends[0].anim >= 320 && g_blends[0].anim <= 324);
        assert(g_blends[0].blend == 3.5f);
        assert(g_finishCalls.size() == 1 &&
               g_finishCalls[0].assoc == g_anim.b &&
               g_finishCalls[0].callback ==
                   static_cast<void*>(finishRunAnimCB) &&
               g_finishCalls[0].data == task);
        assert(Get<void*>(task, 0x10) == g_anim.b);
        assert(g_handCtors.size() == 2);
        assert(g_handCtors[0].model == 396 && g_handCtors[0].isLeft);
        assert(g_handCtors[1].model == 397 && !g_handCtors[1].isLeft);
        assert(g_handCtors[0].ped == g_ped.b);
        assert(g_objectAllocSizes.size() == 2 &&
               g_objectAllocSizes[0] == 0x218);
        assert(task->m_pLeftHand == g_handCtors[0].self);
        assert(task->m_pRightHand == g_handCtors[1].self);
        assert(g_worldAdds.size() == 2);
        assert(g_getAssoc.size() == 2 &&
               g_getAssoc[0] == std::make_pair(79, 322) &&
               g_getAssoc[1] == std::make_pair(80, 322));
        assert(g_addAnims.size() == 2);
        assert(g_addAnims[0].clump ==
               static_cast<char*>(g_handCtors[0].self) + 0x100);
        assert(g_addAnims[1].clump ==
               static_cast<char*>(g_handCtors[1].self) + 0x100);
        assert(g_addAnims[0].hierarchy == g_hierarchy &&
               g_addAnims[0].flags == 0);
        assert(nNoTempObjects == 2);
        delete task;
        assert(g_worldRemoves.size() == 2 &&
               g_handDeletes.size() == 2);
        assert(nNoTempObjects == 0);
    }

    // StartAnim group 78 variants: only the left hand.
    for (int variant = 0; variant < 3; ++variant) {
        ResetFakes();
        Task* task = MakeTask(320, 1.0f, 0, false);
        if (variant == 0)
            g_holdingResult = g_holding; // holding: IK arm0 skipped
        if (variant == 1)
            g_ikResult[0] = 1;
        if (variant == 2) {
            Put<int8>(g_ped.b, 0x8DC, 2);
            Put<int32>(g_ped.b, 2 * 0x20 + 0x730, 9);
        }
        task->StartAnim(Ped());
        assert(g_blends.size() == 1 && g_blends[0].group == 78);
        if (variant == 0)
            assert(g_ikCalls.empty());
        assert(g_handCtors.size() == 1 &&
               g_handCtors[0].model == 394 &&
               g_handCtors[0].isLeft);
        assert(task->m_pRightHand == nullptr);
        assert(nNoTempObjects == 1);
        delete task;
        assert(nNoTempObjects == 0);
    }

    // m_animId == -1: blend + callback, no hands.
    ResetFakes();
    {
        Task* task = MakeTask(-1, 1.0f, 0, false);
        task->StartAnim(Ped());
        assert(g_blends.size() == 1 && g_finishCalls.size() == 1);
        assert(g_handCtors.empty() && nNoTempObjects == 0);
        delete task;
    }

    // Failed hand allocation: slot overwritten with null, no
    // world Add / count; group 77 still tries the right hand,
    // group 78 returns after the left.
    ResetFakes();
    {
        Task* task = MakeTask(321, 1.0f, 0, false);
        Put<void*>(task, 0x28, g_holding); // stale left pointer
        g_objectNullsQueued = 1;
        task->StartAnim(Ped()); // group 77
        assert(task->m_pLeftHand == nullptr);
        assert(task->m_pRightHand != nullptr);
        assert(g_worldAdds.size() == 1 && nNoTempObjects == 1);
        delete task;
        assert(nNoTempObjects == 0);
    }
    ResetFakes();
    {
        Task* task = MakeTask(321, 1.0f, 0, false);
        g_ikResult[0] = 1; // group 78
        g_objectNullsQueued = 1;
        task->StartAnim(Ped());
        assert(g_objectAllocSizes.size() == 1);
        assert(task->m_pLeftHand == nullptr &&
               task->m_pRightHand == nullptr);
        assert(nNoTempObjects == 0);
        delete task;
    }

    // Destructor anim cleanup (placement, so fields stay
    // readable): callback reset, flags |= 4, blend-out -1.0f
    // only when !hold && f30 > 0 && f34 >= 0.
    struct AnimCase {
        bool hold;
        float f30, f34, expected;
    };
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const AnimCase cases[] = {
        {false, 1.0f, 0.5f, -1.0f}, {true, 1.0f, 0.5f, 0.5f},
        {false, 0.0f, 0.5f, 0.5f},  {false, -1.0f, 0.5f, 0.5f},
        {false, 1.0f, -0.5f, -0.5f}, {false, nan, 0.5f, 0.5f},
        {false, 1.0f, nan, nan},
    };
    for (const AnimCase& c : cases) {
        ResetFakes();
        alignas(8) char buf[sizeof(Task)];
        std::memset(buf, 0, sizeof(buf));
        Task* task = ::new (buf) Task(static_cast<AnimationId>(321),
                                    1.0f, 0, c.hold);
        Put<void*>(task, 0x10, g_anim.b);
        Put<uint16>(g_anim.b, 0x46, 0x10);
        Put<float>(g_anim.b, 0x30, c.f30);
        Put<float>(g_anim.b, 0x34, c.f34);
        task->~Task();
        assert(g_finishCalls.size() == 1 &&
               g_finishCalls[0].assoc == g_anim.b &&
               g_finishCalls[0].callback ==
                   static_cast<void*>(defaultAnimCB) &&
               g_finishCalls[0].data == nullptr);
        assert(Get<uint16>(g_anim.b, 0x46) == 0x14);
        const float got = Get<float>(g_anim.b, 0x34);
        assert(got == c.expected ||
               (std::isnan(got) && std::isnan(c.expected)));
        assert(Get<void*>(task, 0x10) == nullptr);
    }

    // Destructor: Remove nulling the slot still decrements and
    // skips the deleting destructor for that hand.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->StartAnim(Ped()); // both hands, nNoTempObjects = 2
        assert(nNoTempObjects == 2);
        g_removeNullsSlot =
            reinterpret_cast<void**>(&task->m_pLeftHand);
        delete task;
        assert(g_worldRemoves.size() == 2);
        assert(g_handDeletes.size() == 1); // right hand only
        assert(nNoTempObjects == 0);
        std::free(g_worldRemoves[0]); // left hand leaked by design
    }

    // MakeAbortable forwards to CTaskSimpleAnim.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_makeAbortableResult = false;
        assert(task->MakeAbortable(Ped(), 3, nullptr) == false);
        assert(g_makeAbortableArgs[0] == task &&
               g_makeAbortableArgs[1] == g_ped.b &&
               g_makeAbortableArgs[2] == nullptr &&
               g_makeAbortablePriority == 3);
        delete task;
    }

    // Serialize bytes + CreateTask flag swap (quirk), with fence.
    ResetFakes();
    {
        Task* task = MakeTask(323, 1.25f, 1, false); // fat, !hold
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 5);
        assert(g_save.size() == 4 + 4 + 4 + 1 + 1);
        assert(Get<int32>(g_save.data(), 0) == 425);
        assert(Get<int32>(g_save.data(), 4) == 323);
        assert(Get<float>(g_save.data(), 8) == 1.25f);
        assert(static_cast<uint8>(g_save[12]) == 1); // useFatHands
        assert(static_cast<uint8>(g_save[13]) == 0); // holdLastFrame
        delete task;

        // Feed the same fields back (fence word before each):
        // first byte lands in hold, second in useFatHands.
        PushFence();
        PushLoad<int32>(323);
        PushFence();
        PushLoad<float>(1.25f);
        PushFence();
        PushLoad<uint8>(1);
        PushFence();
        PushLoad<uint8>(0);
        Task* created = static_cast<Task*>(Task::CreateTask());
        assert(created->m_animId == 323 &&
               created->m_fBlendDelta == 1.25f);
        assert(created->m_useFatHands == false); // swapped
        assert((Flags(created) & 4) != 0);       // hold set
        assert(g_loadPos == g_load.size());
        delete created;
    }

    // Serialize error path: wrong task type.
    ResetFakes();
    {
        BadTask bad;
        bad.Serialize();
        assert(g_save.size() == 4 &&
               Get<int32>(g_save.data(), 0) == 999);
        assert(g_serializeErrors == 1 &&
               g_serializeErrorArgs[0] == 425 &&
               g_serializeErrorArgs[1] == 999);
    }

    std::printf("test_task_simple_play_hand_signal_anim: OK\n");
    return 0;
}
