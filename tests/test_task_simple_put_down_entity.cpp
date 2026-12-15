// Host tests for CTaskSimplePutDownEntity
// (source/game/Task/TaskSimplePutDownEntity.cpp). The
// already-reversed CTaskSimpleHoldEntity ctors/dtor/virtuals
// and CTask::operator new/delete/StopTimer/Serialize are
// recording weak fakes (attribute in front, out-of-line) that
// write the same fields the real HoldEntity ctors write,
// including leaving m_fHeadingOffset/m_nAnimFlags unwritten
// where the original does; the not-yet-reversed CTaskSimple
// base symbols (weak inert stubs in collision_stubs.cpp) are
// strong here. No libc/libm/std::/global new/delete stubs;
// the base typeinfo is provided as data like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskSimplePutDownEntity.h"

namespace {
int g_failures = 0;
#define CHECK(cond)                                              \
    do {                                                         \
        if (!(cond)) {                                           \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,  \
                        #cond);                                  \
            ++g_failures;                                        \
        }                                                        \
    } while (0)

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
constexpr int32 kPoison = static_cast<int32>(0xCDCDCDCDu);

int g_register = 0, g_addRef = 0, g_lastAddRef = -1;
int g_holdCtor1 = 0, g_holdCtor2 = 0, g_holdCtor3 = 0;
int g_holdDtor = 0, g_makeAbortable = 0, g_processPed = 0;
int g_setPedPosition = 0, g_taskNew = 0, g_taskDelete = 0;
std::size_t g_lastNewSize = 0;
bool g_lastDontDrop = true;
const char* g_lastAnimName = nullptr;
const char* g_lastBlockName = nullptr;
void* g_lastRegisterRef = nullptr;
alignas(8) char g_animBlocks[0x20 * 200];
alignas(8) char g_hierarchy[0x40];
alignas(8) char g_entity[0x100];

void Reset() {
    g_register = g_addRef = g_holdCtor1 = g_holdCtor2 = 0;
    g_holdCtor3 = g_holdDtor = g_makeAbortable = 0;
    g_processPed = g_setPedPosition = g_taskNew = 0;
    g_taskDelete = 0;
    g_lastAddRef = -1;
    g_lastNewSize = 0;
    g_lastDontDrop = true;
    g_lastAnimName = g_lastBlockName = nullptr;
    g_lastRegisterRef = nullptr;
    std::memset(g_entity, 0, sizeof(g_entity));
}

// Field writes shared by the real HoldEntity ctors (see
// TaskSimpleHoldEntity.h); heading/flags deliberately not
// touched here.
void FakeInitHold(void* self, void* entity,
                  const CVector* offset, uint8 boneId,
                  uint8 orientateFlags) {
    Put<void*>(self, 0x08, nullptr); // m_pParent (CTaskSimple)
    Put<void*>(self, 0x10, entity);
    Put<CVector>(self, 0x18,
                 offset ? *offset : CVector(0, 0, 0));
    Put<uint8>(self, 0x24, boneId);
    Put<uint8>(self, 0x25, orientateFlags);
    Put<uint8>(self, 0x48, 0); // m_bIsFinished
    Put<uint8>(self, 0x49, 1); // m_bIsFirstTime
    Put<void*>(self, 0x50, nullptr); // m_pAnim
    if (entity) {
        Put<uint64>(entity, 0x28,
                    Get<uint64>(entity, 0x28) | 0x400);
        ++g_register;
        g_lastRegisterRef = static_cast<char*>(self) + 0x10;
    }
}
} // namespace

// --- base typeinfo data -----------------------------------------
extern "C" {
char holdEntityTypeInfo[32]
    asm("_ZTI21CTaskSimpleHoldEntity");
} // extern "C"

// --- strong stubs (base not reversed yet) -----------------------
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
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubHoldCtor1(
    void* self, void* entity, const CVector* offset,
    uint8 boneId, uint8 orientateFlags, int32 animId,
    int32 animGroup, bool dontDrop)
    asm("_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb");
__attribute__((weak)) void StubHoldCtor1(
    void* self, void* entity, const CVector* offset,
    uint8 boneId, uint8 orientateFlags, int32 animId,
    int32 animGroup, bool dontDrop) {
    ++g_holdCtor1;
    g_lastDontDrop = dontDrop;
    Put<int32>(self, 0x2C, animId);
    Put<int32>(self, 0x30, animGroup);
    Put<void*>(self, 0x38, nullptr);
    Put<void*>(self, 0x40, nullptr);
    Put<uint8>(self, 0x4A, dontDrop ? 1 : 0);
    FakeInitHold(self, entity, offset, boneId, orientateFlags);
}
__attribute__((weak)) void StubHoldCtor2(
    void* self, void* entity, const CVector* offset,
    uint8 boneId, uint8 orientateFlags, const char* animName,
    const char* blockName, int32 animFlags)
    asm("_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhhPKcS6_i");
__attribute__((weak)) void StubHoldCtor2(
    void* self, void* entity, const CVector* offset,
    uint8 boneId, uint8 orientateFlags, const char* animName,
    const char* blockName, int32 animFlags) {
    ++g_holdCtor2;
    g_lastAnimName = animName;
    g_lastBlockName = blockName;
    Put<int32>(self, 0x2C, 0xBF);
    Put<int32>(self, 0x30, 0);
    Put<uint8>(self, 0x4A, 0);
    FakeInitHold(self, entity, offset, boneId, orientateFlags);
    Put<int32>(self, 0x34, animFlags);
    Put<void*>(self, 0x38, g_animBlocks + 0x20 * 5);
    Put<void*>(self, 0x40, g_hierarchy);
    ++g_addRef;
    g_lastAddRef = 5;
}
__attribute__((weak)) void StubHoldCtor3(
    void* self, void* entity, const CVector* offset,
    uint8 boneId, uint8 orientateFlags, void* animBlock,
    void* animHierarchy, int32 animFlags)
    asm("_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyi");
__attribute__((weak)) void StubHoldCtor3(
    void* self, void* entity, const CVector* offset,
    uint8 boneId, uint8 orientateFlags, void* animBlock,
    void* animHierarchy, int32 animFlags) {
    ++g_holdCtor3;
    Put<float>(self, 0x28, 0.0f); // m_fHeadingOffset
    Put<int32>(self, 0x2C, 0xBF);
    Put<int32>(self, 0x30, 0);
    Put<uint8>(self, 0x4A, 0);
    FakeInitHold(self, entity, offset, boneId, orientateFlags);
    Put<int32>(self, 0x34, animFlags);
    Put<void*>(self, 0x38, animBlock);
    Put<void*>(self, 0x40, animHierarchy);
    ++g_addRef;
    g_lastAddRef = static_cast<int32>(
        (static_cast<char*>(animBlock) - g_animBlocks) >> 5);
}
__attribute__((weak)) void StubHoldDtor1(void*)
    asm("_ZN21CTaskSimpleHoldEntityD1Ev");
__attribute__((weak)) void StubHoldDtor1(void*) {}
__attribute__((weak)) void StubHoldDtor2(void*)
    asm("_ZN21CTaskSimpleHoldEntityD2Ev");
__attribute__((weak)) void StubHoldDtor2(void*) {
    ++g_holdDtor;
}
__attribute__((weak)) bool StubMakeAbortable(void*, void*,
                                             int32,
                                             const void*)
    asm("_ZN21CTaskSimpleHoldEntity13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*,
                                             int32,
                                             const void*) {
    ++g_makeAbortable;
    return false;
}
__attribute__((weak)) bool StubProcessPed(void*, void*)
    asm("_ZN21CTaskSimpleHoldEntity10ProcessPedEP4CPed");
__attribute__((weak)) bool StubProcessPed(void*, void*) {
    ++g_processPed;
    return false;
}
__attribute__((weak)) bool StubSetPedPosition(void*, void*)
    asm("_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubSetPedPosition(void*, void*) {
    ++g_setPedPosition;
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    ++g_taskNew;
    g_lastNewSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xCD, size); // poison: unwritten = visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDelete;
    std::free(p);
}
} // extern "C"

int main() {
    CHECK(sizeof(CTaskSimplePutDownEntity) == 0x60);

    // --- default ctor (poisoned storage) ---
    Reset();
    {
        alignas(8) char buf[0x60];
        std::memset(buf, 0xCD, sizeof(buf));
        auto* task = ::new (buf) CTaskSimplePutDownEntity();
        CHECK(task->GetTaskType() == 309);
        CHECK(task->m_pHoldEntity == nullptr);
        CHECK(Near(task->m_vecAttachOffset.x, 0.0f));
        CHECK(Near(task->m_vecAttachOffset.y, 0.0f));
        CHECK(Near(task->m_vecAttachOffset.z, 0.0f));
        CHECK(task->m_nBoneId == 6);
        CHECK(task->m_nOrientateFlags == 1);
        CHECK(task->m_nAnimId == 0xBF);
        CHECK(task->m_nAnimGroup == 0);
        CHECK(task->m_pAnimBlock == nullptr);
        CHECK(task->m_pAnimHierarchy == nullptr);
        CHECK(task->m_pAnim == nullptr);
        CHECK(!task->m_bIsFinished && task->m_bIsFirstTime);
        CHECK(!task->m_bDontDropWhenAnimDone);
        CHECK(Near(task->m_fTimeToDrop, 0.6f));
        CHECK(Near(task->GetTimeToDrop(), 0.6f));
        task->SetTimeToDrop(0.25f);
        CHECK(Near(task->m_fTimeToDrop, 0.25f));
        // Quirks: heading/flags never written.
        CHECK(Get<int32>(task, 0x28) == kPoison);
        CHECK(Get<int32>(task, 0x34) == kPoison);
        CHECK(g_register == 0);
        CHECK(g_holdCtor1 == 1 && !g_lastDontDrop);
        task->~CTaskSimplePutDownEntity();
        CHECK(g_holdDtor == 1);
    }

    // --- ctor 1 + Clone (non-hierarchy path) ---
    Reset();
    {
        alignas(8) char buf[0x60];
        std::memset(buf, 0xCD, sizeof(buf));
        CVector offset(1, 2, 3);
        auto* task = ::new (buf) CTaskSimplePutDownEntity(
            reinterpret_cast<CEntity*>(g_entity), &offset, 6,
            0x10, static_cast<AnimationId>(0x13F),
            static_cast<AssocGroupId>(0x52), 0.43333334f);
        CHECK(task->GetTaskType() == 309);
        CHECK(task->m_pHoldEntity ==
              reinterpret_cast<CEntity*>(g_entity));
        CHECK(Near(task->m_vecAttachOffset.y, 2.0f));
        CHECK(task->m_nBoneId == 6);
        CHECK(task->m_nOrientateFlags == 0x10);
        CHECK(task->m_nAnimId == 0x13F);
        CHECK(task->m_nAnimGroup == 0x52);
        CHECK(!task->m_bDontDropWhenAnimDone);
        CHECK(Near(task->m_fTimeToDrop, 0.43333334f));
        CHECK(Get<int32>(task, 0x28) == kPoison);
        CHECK(Get<int32>(task, 0x34) == kPoison);
        CHECK(g_register == 1);
        CHECK(g_lastRegisterRef ==
              static_cast<char*>(buf) + 0x10);
        CHECK(Get<uint64>(g_entity, 0x28) & 0x400);

        // Inherited virtuals dispatch to HoldEntity.
        CTask* base = task;
        CHECK(base->GetTaskType() == 309);
        CHECK(!task->ProcessPed(nullptr));
        CHECK(g_processPed == 1);
        CHECK(!task->MakeAbortable(nullptr, 1, nullptr));
        CHECK(g_makeAbortable == 1);
        CHECK(!task->SetPedPosition(nullptr));
        CHECK(g_setPedPosition == 1);

        task->m_bDontDropWhenAnimDone = true;
        CTask* cloneBase = task->Clone();
        auto* clone =
            static_cast<CTaskSimplePutDownEntity*>(cloneBase);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x60);
        CHECK(clone->GetTaskType() == 309);
        CHECK(clone->m_pHoldEntity == task->m_pHoldEntity);
        CHECK(Near(clone->m_vecAttachOffset.z, 3.0f));
        CHECK(clone->m_nAnimId == 0x13F);
        CHECK(clone->m_nAnimGroup == 0x52);
        // Clone forces dont-drop false, copies the time, and
        // leaves heading/flags unwritten (poisoned alloc).
        CHECK(!clone->m_bDontDropWhenAnimDone);
        CHECK(Near(clone->m_fTimeToDrop, 0.43333334f));
        CHECK(Get<int32>(clone, 0x28) == kPoison);
        CHECK(Get<int32>(clone, 0x34) == kPoison);
        CHECK(g_register == 2);
        delete cloneBase;
        CHECK(g_taskDelete == 1);
        CHECK(g_holdDtor == 1);
        task->~CTaskSimplePutDownEntity();
        CHECK(g_holdDtor == 2);
    }

    // --- ctor 1 with nullptr entity/offset ---
    Reset();
    {
        CTaskSimplePutDownEntity task(
            nullptr, nullptr, 2, 3,
            static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), 1.5f);
        CHECK(task.m_pHoldEntity == nullptr);
        CHECK(Near(task.m_vecAttachOffset.x, 0.0f));
        CHECK(Near(task.m_fTimeToDrop, 1.5f));
        CHECK(g_register == 0);
    }

    // --- ctor 2 (names) + Clone (hierarchy path) ---
    Reset();
    {
        alignas(8) char buf[0x60];
        std::memset(buf, 0xCD, sizeof(buf));
        auto* task = ::new (buf) CTaskSimplePutDownEntity(
            reinterpret_cast<CEntity*>(g_entity), nullptr, 1,
            2, "animname", "blockname", 0x123, 0.36666667f);
        CHECK(g_holdCtor2 == 1);
        CHECK(std::strcmp(g_lastAnimName, "animname") == 0);
        CHECK(std::strcmp(g_lastBlockName, "blockname") == 0);
        CHECK(task->m_nAnimId == 0xBF);
        CHECK(task->m_nAnimGroup == 0);
        CHECK(task->m_nAnimFlags == 0x123);
        CHECK(task->m_pAnimBlock != nullptr);
        CHECK(task->m_pAnimHierarchy != nullptr);
        CHECK(g_addRef == 1 && g_lastAddRef == 5);
        CHECK(Near(task->m_fTimeToDrop, 0.36666667f));
        // Ctor 2 never writes the heading offset.
        CHECK(Get<int32>(task, 0x28) == kPoison);

        CTask* cloneBase = task->Clone();
        auto* clone =
            static_cast<CTaskSimplePutDownEntity*>(cloneBase);
        CHECK(g_holdCtor3 == 1); // hierarchy Clone path
        CHECK(g_addRef == 2 && g_lastAddRef == 5);
        CHECK(clone->m_nAnimFlags == 0x123);
        CHECK(clone->m_pAnimBlock == task->m_pAnimBlock);
        CHECK(clone->m_pAnimHierarchy ==
              task->m_pAnimHierarchy);
        CHECK(Near(clone->m_fHeadingOffset, 0.0f));
        CHECK(Near(clone->m_fTimeToDrop, 0.36666667f));
        CHECK(!clone->m_bDontDropWhenAnimDone);
        delete cloneBase;
        task->~CTaskSimplePutDownEntity();
    }

    // --- ctor 3 (block/hierarchy) ---
    Reset();
    {
        auto* block = reinterpret_cast<CAnimBlock*>(
            g_animBlocks + 0x20 * 7);
        auto* hierarchy =
            reinterpret_cast<CAnimBlendHierarchy*>(g_hierarchy);
        CTaskSimplePutDownEntity task(
            reinterpret_cast<CEntity*>(g_entity), nullptr, 6,
            1, block, hierarchy, 0x77, 2.5f);
        CHECK(g_holdCtor3 == 1);
        CHECK(g_addRef == 1 && g_lastAddRef == 7);
        CHECK(Near(task.m_fHeadingOffset, 0.0f));
        CHECK(task.m_nAnimId == 0xBF && task.m_nAnimGroup == 0);
        CHECK(task.m_nAnimFlags == 0x77);
        CHECK(task.m_pAnimBlock == block);
        CHECK(task.m_pAnimHierarchy == hierarchy);
        CHECK(Near(task.m_fTimeToDrop, 2.5f));
        CHECK(g_register == 1);
    }

    if (g_failures == 0)
        std::printf("test_task_simple_put_down_entity OK\n");
    return g_failures ? 1 : 0;
}
