// Host tests for CTaskSimpleTriggerLookAt
// (source/game/Task/TaskSimpleTriggerLookAt.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the rest are strong and live only here. The
// CTaskSimple base and CTask::operator new/delete are strong
// (collision_stubs.cpp only carries weak inert versions).
// No libc/libm/std::/global new/delete/vtable stubs; the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "game/Task/TaskSimpleTriggerLookAt.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

Raw g_entity;
Raw g_ped;
Raw g_poolPed;

int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerSlot = nullptr;
int g_cleanupCalls = 0;
void* g_cleanupEntity = nullptr;
void** g_cleanupSlot = nullptr;

struct LookAtCall {
    int calls = 0;
    void* manager = nullptr;
    std::string name;
    void* ped = nullptr;
    void* entity = nullptr;
    int32 duration = 0;
    int32 boneTag = 0;
    RwV3d* offset = nullptr;
    int32 keepHeadStill = -1;
    float speed = 0.0f;
    int32 blendTime = 0;
    int32 priority = 0;
    int32 force = -1;
};
LookAtCall g_lookAt;

int32 g_poolRef = 4242;
int g_poolRefCalls = 0;
void* g_poolRefPed = nullptr;
int g_getPedCalls = 0;
int32 g_getPedRef = 0;
int g_fenceCalls = 0;
int g_serializeErrorCalls = 0;
int32 g_serializeErrorExpected = 0;
int32 g_serializeErrorActual = 0;

uint8 g_saveBuf[256];
std::size_t g_saveLen = 0;
std::string g_saveSizes;
const void* g_savePtrs[16] = {};
int g_saveCalls = 0;
uint8 g_loadBuf[256];
std::size_t g_loadLen = 0;
std::size_t g_loadPos = 0;
void ResetSave() {
    g_saveLen = 0;
    g_saveSizes.clear();
    g_saveCalls = 0;
}
void SetLoad(const uint8* data, std::size_t len) {
    std::memcpy(g_loadBuf, data, len);
    g_loadLen = len;
    g_loadPos = 0;
}
void ResetCounts() {
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerSlot = g_cleanupSlot = nullptr;
    g_lookAt = LookAtCall();
    g_poolRefCalls = g_getPedCalls = g_fenceCalls = 0;
    g_serializeErrorCalls = 0;
}
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
alignas(16) char ikChainMan[0x100] asm("g_ikChainMan");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (base / not reversed yet) ---------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
int32 StubGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void* ped) {
    ++g_poolRefCalls;
    g_poolRefPed = ped;
    return g_poolRef;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                void** slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                void** slot) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerSlot = slot;
}
__attribute__((weak)) void StubCleanUpOldReference(void* entity,
                                                   void** slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUpOldReference(void* entity,
                                                   void** slot) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupSlot = slot;
}
__attribute__((weak)) void StubIKLookAt(
    void* manager, char* name, void* ped, void* entity,
    int32 duration, int32 boneTag, RwV3d* offset,
    uint8 keepHeadStill, float speed, int32 blendTime,
    int32 priority, uint8 force)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubIKLookAt(
    void* manager, char* name, void* ped, void* entity,
    int32 duration, int32 boneTag, RwV3d* offset,
    uint8 keepHeadStill, float speed, int32 blendTime,
    int32 priority, uint8 force) {
    ++g_lookAt.calls;
    g_lookAt.manager = manager;
    g_lookAt.name = name;
    g_lookAt.ped = ped;
    g_lookAt.entity = entity;
    g_lookAt.duration = duration;
    g_lookAt.boneTag = boneTag;
    g_lookAt.offset = offset;
    g_lookAt.keepHeadStill = keepHeadStill;
    g_lookAt.speed = speed;
    g_lookAt.blendTime = blendTime;
    g_lookAt.priority = priority;
    g_lookAt.force = force;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_getPedRef = ref;
    return g_poolPed.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    std::memcpy(g_saveBuf + g_saveLen, data, size);
    g_saveLen += size;
    g_saveSizes += static_cast<char>('0' + size);
    if (size >= 10)
        g_saveSizes.back() = 'C'; // 12-byte RwV3d
    g_savePtrs[g_saveCalls++] = data;
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    assert(g_loadPos + size <= g_loadLen);
    std::memcpy(data, g_loadBuf + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

namespace {
struct WrongTypeTask : CTaskSimpleTriggerLookAt {
    WrongTypeTask()
        : CTaskSimpleTriggerLookAt(nullptr, 1, 2, {0, 0, 0}, 0,
                                   1.0f, 3, 4) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor with entity: registers, sets m_nonNullEntity,
    // truncates priority to int8. Dtor cleans up.
    {
        ResetCounts();
        {
            CTaskSimpleTriggerLookAt task(
                Entity(), 5000, 7, {1.0f, 2.0f, 3.0f}, 1, 0.5f,
                250, 300);
            assert(task.m_pEntity == Entity());
            assert(task.m_time == 5000);
            assert(task.m_offsetBoneTag == 7);
            assert(task.m_offsetPos.x == 1.0f);
            assert(task.m_offsetPos.y == 2.0f);
            assert(task.m_offsetPos.z == 3.0f);
            assert(task.m_useTorso == 1);
            assert(task.m_speed == 0.5f);
            assert(task.m_blendTime == 250);
            assert(task.m_nonNullEntity == 1);
            assert(task.m_priority == 44); // 300 truncated
            assert(g_registerCalls == 1);
            assert(g_registerEntity == g_entity.b);
            assert(g_registerSlot ==
                   reinterpret_cast<void**>(&task.m_pEntity));
            assert(task.GetTaskType() == 269);
            assert(task.MakeAbortable(nullptr, 0, nullptr));
            assert(task.MakeAbortable(Ped(), 2, nullptr));
        }
        assert(g_cleanupCalls == 1);
        assert(g_cleanupEntity == g_entity.b);
    }
    // Ctor with null entity: no register/cleanup, flag clear.
    {
        ResetCounts();
        {
            CTaskSimpleTriggerLookAt task(nullptr, -1, -2,
                                          {0, 0, 0}, 0, 1.0f, 0,
                                          -5);
            assert(task.m_nonNullEntity == 0);
            assert(task.m_priority == -5);
            assert(g_registerCalls == 0);
        }
        assert(g_cleanupCalls == 0);
    }

    // Clone verbatim with a live entity.
    {
        ResetCounts();
        CTaskSimpleTriggerLookAt task(Entity(), 5000, 7,
                                      {1, 2, 3}, 1, 0.5f, 250,
                                      -3);
        CTask* clone = task.Clone();
        auto* c = static_cast<CTaskSimpleTriggerLookAt*>(clone);
        assert(c->m_pEntity == Entity());
        assert(c->m_time == 5000 && c->m_offsetBoneTag == 7);
        assert(c->m_offsetPos.y == 2.0f);
        assert(c->m_useTorso == 1 && c->m_speed == 0.5f);
        assert(c->m_blendTime == 250 && c->m_priority == -3);
        assert(c->m_nonNullEntity == 1);
        delete clone;
    }
    // Clone quirk: null entity + bone tag >= 0 -> 100 / -1.
    {
        CTaskSimpleTriggerLookAt task(nullptr, 5000, 0,
                                      {0, 0, 0}, 0, 1.0f, 0, 0);
        CTask* clone = task.Clone();
        auto* c = static_cast<CTaskSimpleTriggerLookAt*>(clone);
        assert(c->m_time == 100);
        assert(c->m_offsetBoneTag == -1);
        delete clone;
    }
    // Clone with null entity but negative bone tag: verbatim.
    {
        CTaskSimpleTriggerLookAt task(nullptr, 5000, -1,
                                      {0, 0, 0}, 0, 1.0f, 0, 0);
        CTask* clone = task.Clone();
        auto* c = static_cast<CTaskSimpleTriggerLookAt*>(clone);
        assert(c->m_time == 5000);
        assert(c->m_offsetBoneTag == -1);
        delete clone;
    }

    // ProcessPed forwards everything, always returns true.
    {
        ResetCounts();
        CTaskSimpleTriggerLookAt task(Entity(), 5000, 7,
                                      {1, 2, 3}, 1, 0.5f, 250,
                                      -3);
        assert(task.ProcessPed(Ped()));
        assert(g_lookAt.calls == 1);
        assert(g_lookAt.manager == ikChainMan);
        assert(g_lookAt.name == "TaskTriggerLookAt");
        assert(g_lookAt.ped == g_ped.b);
        assert(g_lookAt.entity == g_entity.b);
        assert(g_lookAt.duration == 5000);
        assert(g_lookAt.boneTag == 7);
        assert(g_lookAt.offset == &task.m_offsetPos);
        assert(g_lookAt.keepHeadStill == 1); // m_useTorso slot
        assert(g_lookAt.speed == 0.5f);
        assert(g_lookAt.blendTime == 250);
        assert(g_lookAt.priority == -3); // sign-extended
        assert(g_lookAt.force == 0);
    }
    // ProcessPed with a dead entity reference: no call.
    {
        ResetCounts();
        CTaskSimpleTriggerLookAt task(Entity(), 5000, 7,
                                      {0, 0, 0}, 0, 1.0f, 0, 0);
        task.m_pEntity = nullptr; // reference died
        assert(task.m_nonNullEntity == 1);
        assert(task.ProcessPed(Ped()));
        assert(g_lookAt.calls == 0);
    }
    // ProcessPed with a deliberately null entity: call runs.
    {
        ResetCounts();
        CTaskSimpleTriggerLookAt task(nullptr, 100, -1,
                                      {0, 0, 0}, 0, 1.0f, 0, 0);
        assert(task.ProcessPed(Ped()));
        assert(g_lookAt.calls == 1);
        assert(g_lookAt.entity == nullptr);
    }

    // Serialize a ped entity: type, pool ref, then members;
    // bool8/int8 members saved directly from the object.
    {
        ResetCounts();
        ResetSave();
        useDataFence = 0;
        std::memset(g_entity.b, 0, sizeof(g_entity.b));
        Put<uint8>(g_entity.b, 0x5A, 0x03); // ped type
        CTaskSimpleTriggerLookAt task(Entity(), 5000, 7,
                                      {1, 2, 3}, 1, 0.5f, 250,
                                      -3);
        task.Serialize();
        assert(g_poolRefCalls == 1);
        assert(g_poolRefPed == g_entity.b);
        assert(g_saveSizes == "4444C14411");
        assert(Get<int32>(g_saveBuf, 0) == 269);
        assert(Get<int32>(g_saveBuf, 4) == 4242);
        assert(Get<int32>(g_saveBuf, 8) == 5000);
        assert(Get<int32>(g_saveBuf, 12) == 7);
        assert(Get<float>(g_saveBuf, 16) == 1.0f);
        assert(Get<float>(g_saveBuf, 20) == 2.0f);
        assert(Get<float>(g_saveBuf, 24) == 3.0f);
        assert(g_saveBuf[28] == 1); // m_useTorso
        assert(Get<float>(g_saveBuf, 29) == 0.5f);
        assert(Get<int32>(g_saveBuf, 33) == 250);
        assert(g_saveBuf[37] == 1); // m_nonNullEntity
        assert(static_cast<int8>(g_saveBuf[38]) == -3);
        assert(g_saveLen == 39);
        // Direct saves point into the task; copied ones don't.
        assert(g_savePtrs[5] == &task.m_useTorso);
        assert(g_savePtrs[8] == &task.m_nonNullEntity);
        assert(g_savePtrs[9] == &task.m_priority);
        assert(g_savePtrs[0] != &task);
        assert(g_fenceCalls == 0);
        // With the fence on: one fence per saved value.
        ResetSave();
        useDataFence = 1;
        task.Serialize();
        assert(g_fenceCalls == 10);
        assert(g_saveLen == 39);
        useDataFence = 0;
    }
    // Serialize a non-ped entity and a null entity: ref -1,
    // no pool lookup.
    {
        ResetCounts();
        ResetSave();
        Put<uint8>(g_entity.b, 0x5A, 0x02); // vehicle type
        CTaskSimpleTriggerLookAt task(Entity(), 1, 2, {0, 0, 0},
                                      0, 1.0f, 3, 4);
        task.Serialize();
        assert(g_poolRefCalls == 0);
        assert(Get<int32>(g_saveBuf, 4) == -1);
        ResetSave();
        CTaskSimpleTriggerLookAt nullTask(nullptr, 1, 2,
                                          {0, 0, 0}, 0, 1.0f, 3,
                                          4);
        nullTask.Serialize();
        assert(g_poolRefCalls == 0);
        assert(Get<int32>(g_saveBuf, 4) == -1);
        assert(g_saveBuf[37] == 0); // m_nonNullEntity
    }
    // Serialize with a wrong (overridden) task type errors
    // out after saving the type (virtual dispatch quirk).
    {
        ResetCounts();
        ResetSave();
        WrongTypeTask wrong;
        wrong.Serialize();
        assert(g_saveSizes == "4");
        assert(Get<int32>(g_saveBuf, 0) == 999);
        assert(g_serializeErrorCalls == 1);
        assert(g_serializeErrorExpected == 269);
        assert(g_serializeErrorActual == 999);
    }

    // CreateTask: ref -1 -> null entity; the saved
    // m_nonNullEntity byte is read but discarded.
    {
        ResetCounts();
        uint8 data[35] = {};
        Put<int32>(data, 0, -1);
        Put<int32>(data, 4, 5000);
        Put<int32>(data, 8, 7);
        Put<float>(data, 12, 1.0f);
        Put<float>(data, 16, 2.0f);
        Put<float>(data, 20, 3.0f);
        data[24] = 1; // useTorso
        Put<float>(data, 25, 0.5f);
        Put<int32>(data, 29, 250);
        data[33] = 1; // saved nonNullEntity (discarded)
        data[34] = static_cast<uint8>(-3);
        SetLoad(data, sizeof(data));
        useDataFence = 0;
        CTask* created = CTaskSimpleTriggerLookAt::CreateTask();
        auto* task = static_cast<CTaskSimpleTriggerLookAt*>(created);
        assert(g_getPedCalls == 0);
        assert(task->m_pEntity == nullptr);
        assert(task->m_nonNullEntity == 0); // recomputed
        assert(task->m_time == 5000);
        assert(task->m_offsetBoneTag == 7);
        assert(task->m_offsetPos.z == 3.0f);
        assert(task->m_useTorso == 1);
        assert(task->m_speed == 0.5f);
        assert(task->m_blendTime == 250);
        assert(task->m_priority == -3);
        assert(g_loadPos == sizeof(data));
        delete created;
    }
    // CreateTask with a pool ref: entity from CPools::GetPed,
    // saved nonNullEntity 0 still recomputes to 1; fenced
    // loads consume a 2-byte fence before each value.
    {
        ResetCounts();
        uint8 raw[35] = {};
        Put<int32>(raw, 0, 4242);
        Put<int32>(raw, 4, 100);
        Put<int32>(raw, 8, -1);
        uint8 fenced[35 + 2 * 9] = {};
        const int sizes[9] = {4, 4, 4, 12, 1, 4, 4, 1, 1};
        std::size_t src = 0, dst = 0;
        for (int s : sizes) {
            dst += 2; // fence
            std::memcpy(fenced + dst, raw + src, s);
            src += s;
            dst += s;
        }
        SetLoad(fenced, dst);
        useDataFence = 1;
        CTask* created = CTaskSimpleTriggerLookAt::CreateTask();
        auto* task = static_cast<CTaskSimpleTriggerLookAt*>(created);
        assert(g_getPedCalls == 1);
        assert(g_getPedRef == 4242);
        assert(task->m_pEntity ==
               reinterpret_cast<CEntity*>(g_poolPed.b));
        assert(task->m_nonNullEntity == 1);
        assert(task->m_time == 100);
        assert(task->m_offsetBoneTag == -1);
        assert(useDataFence == 1); // restored after each load
        delete created;
        useDataFence = 0;
    }

    std::printf("test_task_simple_trigger_look_at: all passed\n");
    return 0;
}
