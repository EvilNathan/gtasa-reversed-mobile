// Host tests for CTaskSimpleHoldEntity
// (source/game/Task/TaskSimpleHoldEntity.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong
// and live only here. No libc/libm/std::/global new/delete
// stubs; base typeinfo and the two foreign vtables the code
// references are provided as data like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/Task/TaskSimpleHoldEntity.h"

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

int g_register = 0, g_cleanup = 0, g_addRef = 0, g_removeRef = 0;
int g_lastAddRef = -1, g_lastRemoveRef = -1;
int g_finishCb = 0, g_deleteCb = 0;
void* g_lastFinishFn = nullptr;
void* g_lastDeleteFn = nullptr;
void* g_lastCbData = nullptr;
int g_blendGroup = 0, g_blendHier = 0;
int g_lastBlendGroup = -1, g_lastBlendId = -1;
int32 g_lastBlendFlags = 0;
int g_getBlock = 0, g_getAnim = 0, g_requestModel = 0;
int g_lastModel = -1;
const char* g_lastBlockName = nullptr;
const char* g_lastAnimName = nullptr;
int g_addMoving = 0, g_removeMoving = 0, g_updateFrame = 0;
int g_entitySlot5 = 0, g_entitySlot14 = 0;
bool g_slot5Arg = false, g_slot14Result = false;
int g_eventAdd = 0;
char g_eventCopy[0x38]; // sizeof(CEventSoundQuiet), batch27 §10
void* g_eventGroup = nullptr;
int g_scriptEvent = 0;
void* g_scriptTask = nullptr;
int32 g_scriptType = -1;
bool g_verticalHit = false;
float g_colZ = 0.0f;
float g_lineEndZ = 0.0f;
CVector g_linePoint;
void* g_secondaryQueue[8] = {};
int g_secondaryCount = 0, g_secondaryPos = 0;
bool g_isPlayer = false, g_dropItem = false;
int g_allocateMatrix = 0, g_matrixCopy = 0, g_matrixDtor = 0;
int g_matrixAssign = 0, g_matrixRotate = 0;
int g_matrixUpdate = 0, g_transformPoints = 0;
float g_lastRotate = 0.0f;
Raw g_anims[64];
int g_animCount = 0;
void* NewAnim() {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<float>(anim.b, 0x30, 1.0f);
    return anim.b;
}
Raw g_colModel;
Raw g_hierarchy;
Raw g_boneMatrices;
Raw g_boneNode;
Raw g_intelligence;
Raw g_clump;
void* g_entityVTable[16] = {};
void EntitySlot5(void*, bool arg) {
    ++g_entitySlot5;
    g_slot5Arg = arg;
}
bool EntitySlot14(void*, bool) {
    ++g_entitySlot14;
    return g_slot14Result;
}
void MakeEntity(Raw& e, uint8 type = 4) {
    std::memset(e.b, 0, sizeof(e.b));
    g_entityVTable[5] = reinterpret_cast<void*>(&EntitySlot5);
    g_entityVTable[14] = reinterpret_cast<void*>(&EntitySlot14);
    Put<void*>(e.b, 0, g_entityVTable);
    Put<uint8>(e.b, 0x5A, type);
    Put<float>(e.b, 0x08, 10.0f);
    Put<float>(e.b, 0x0C, 20.0f);
    Put<float>(e.b, 0x10, 30.0f);
}
void MakePed(Raw& ped, Raw& matrix) {
    std::memset(ped.b, 0, sizeof(ped.b));
    std::memset(matrix.b, 0, sizeof(matrix.b));
    // Identity basis, translation (1,2,3).
    Put<float>(matrix.b, 0x00, 1.0f);
    Put<float>(matrix.b, 0x14, 1.0f);
    Put<float>(matrix.b, 0x28, 1.0f);
    Put<float>(matrix.b, 0x30, 1.0f);
    Put<float>(matrix.b, 0x34, 2.0f);
    Put<float>(matrix.b, 0x38, 3.0f);
    Put<void*>(ped.b, 0x18, matrix.b);
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<void*>(ped.b, 0x538, g_intelligence.b);
    Put<float>(ped.b, 0x68, 1.0f);
    Put<float>(ped.b, 0x6C, 2.0f);
    Put<float>(ped.b, 0x70, 3.0f);
}
void Reset() {
    g_register = g_cleanup = g_addRef = g_removeRef = 0;
    g_finishCb = g_deleteCb = 0;
    g_blendGroup = g_blendHier = 0;
    g_getBlock = g_getAnim = g_requestModel = 0;
    g_addMoving = g_removeMoving = g_updateFrame = 0;
    g_entitySlot5 = g_entitySlot14 = 0;
    g_slot14Result = false;
    g_eventAdd = g_scriptEvent = 0;
    g_scriptTask = nullptr;
    g_verticalHit = false;
    g_secondaryCount = g_secondaryPos = 0;
    g_isPlayer = g_dropItem = false;
    g_allocateMatrix = g_matrixCopy = g_matrixDtor = 0;
    g_matrixAssign = g_matrixRotate = 0;
    g_matrixUpdate = g_transformPoints = 0;
    g_animCount = 0;
}
struct Derived : CTaskSimpleHoldEntity {
    float threshold;  // 0x58
    CVector target;   // 0x5C
    int32 type;
    Derived(CEntity* e, int32 t)
        : CTaskSimpleHoldEntity(e, nullptr, 6, 0x10,
                                static_cast<AnimationId>(5),
                                static_cast<AssocGroupId>(0x51),
                                false),
          threshold(0.5f), target(0, 0, 0), type(t) {}
    int32 GetTaskType() const override { return type; }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char animBlocksBuf[0x20 * 200]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
char assocGroupsBuf[0x20 * 128];
char* assocGroupsPtr
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE") =
        assocGroupsBuf;
uint16 noTempObjectsStub asm("_ZN7CObject14nNoTempObjectsE") = 0;
uint32 timerMsStub asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    1234;
float timerStepStub asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
char soundQuietVTable[0x40] asm("_ZTV16CEventSoundQuiet");
char putDownVTable[0x80] asm("_ZTV24CTaskSimplePutDownEntity");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void StubEditableCtor(void*)
    asm("_ZN22CEventEditableResponseC2Ev");
void StubEditableCtor(void*) {}
void StubEditableDtor(void*)
    asm("_ZN22CEventEditableResponseD2Ev");
void StubEditableDtor(void*) {}
void* StubGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGetEventGlobalGroup() {
    static Raw group;
    return group.b;
}
void StubEventGroupAdd(void* group, void* event, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventGroupAdd(void* group, void* event, bool) {
    ++g_eventAdd;
    g_eventGroup = group;
    std::memcpy(g_eventCopy, event, sizeof(g_eventCopy));
}
void* StubGetHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* StubGetHierarchy(void*) { return g_hierarchy.b; }
int32 StubHAnimIndex(void*, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 StubHAnimIndex(void*, int32) { return 2; }
char* StubMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
char* StubMatrixArray(void*) { return g_boneMatrices.b; }
void StubTransformPoints(CVector* out, const CVector* in, int32,
                         const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void StubTransformPoints(CVector* out, const CVector* in, int32,
                         const void* matrix) {
    ++g_transformPoints;
    out->x = in->x + Get<float>(matrix, 0x30);
    out->y = in->y + Get<float>(matrix, 0x34);
    out->z = in->z + Get<float>(matrix, 0x38);
}
void StubScriptCtor(void*, int32 type, void* task, bool)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void StubScriptCtor(void*, int32 type, void* task, bool) {
    ++g_scriptEvent;
    g_scriptType = type;
    g_scriptTask = task;
}
void StubScriptDtor(void*) asm("_ZN19CEventScriptCommandD1Ev");
void StubScriptDtor(void*) {}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_register;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanup;
}
__attribute__((weak)) void* StubGetColModel(void*)
    asm("_ZN7CEntity11GetColModelEv");
__attribute__((weak)) void* StubGetColModel(void*) {
    Put<float>(g_colModel.b, 0x08, 0.5f);
    return g_colModel.b;
}
__attribute__((weak)) void StubUpdateFrame(void*)
    asm("_ZN7CEntity13UpdateRwFrameEv");
__attribute__((weak)) void StubUpdateFrame(void*) {
    ++g_updateFrame;
}
__attribute__((weak)) void* StubGetBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubGetBlock(const char* name) {
    ++g_getBlock;
    g_lastBlockName = name;
    char* block = animBlocksBuf + 0x20 * 5;
    block[0x10] = 1;
    return block;
}
__attribute__((weak)) void* StubGetAnim(const char* name,
                                        const void*)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
__attribute__((weak)) void* StubGetAnim(const char* name,
                                        const void*) {
    ++g_getAnim;
    g_lastAnimName = name;
    return g_hierarchy.b;
}
__attribute__((weak)) void StubAddRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32 index) {
    ++g_addRef;
    g_lastAddRef = index;
}
__attribute__((weak)) void StubRemoveRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32 index) {
    ++g_removeRef;
    g_lastRemoveRef = index;
}
__attribute__((weak)) const char* StubBlockName(int32)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
__attribute__((weak)) const char* StubBlockName(int32) {
    return "blockname";
}
__attribute__((weak)) void* StubBlendHier(void*, void*,
                                          int32 flags, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif");
__attribute__((weak)) void* StubBlendHier(void*, void*,
                                          int32 flags, float) {
    ++g_blendHier;
    g_lastBlendFlags = flags;
    return NewAnim();
}
__attribute__((weak)) void* StubBlendGroup(void*, int32 group,
                                           int32 anim, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendGroup(void*, int32 group,
                                           int32 anim, float) {
    ++g_blendGroup;
    g_lastBlendGroup = group;
    g_lastBlendId = anim;
    return NewAnim();
}
__attribute__((weak)) void StubSetFinish(void*, void* fn,
                                        void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinish(void*, void* fn,
                                        void* data) {
    ++g_finishCb;
    g_lastFinishFn = fn;
    g_lastCbData = data;
}
__attribute__((weak)) void StubSetDelete(void*, void* fn,
                                        void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDelete(void*, void* fn,
                                        void* data) {
    ++g_deleteCb;
    g_lastDeleteFn = fn;
    g_lastCbData = data;
}
__attribute__((weak)) void StubAddMoving(void*)
    asm("_ZN9CPhysical15AddToMovingListEv");
__attribute__((weak)) void StubAddMoving(void*) { ++g_addMoving; }
__attribute__((weak)) void StubRemoveMoving(void*)
    asm("_ZN9CPhysical20RemoveFromMovingListEv");
__attribute__((weak)) void StubRemoveMoving(void*) {
    ++g_removeMoving;
}
__attribute__((weak)) bool StubVerticalLine(
    const CVector& point, float endZ, void* colPoint, void**,
    bool, bool, bool, bool, bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool StubVerticalLine(
    const CVector& point, float endZ, void* colPoint, void**,
    bool, bool, bool, bool, bool, bool, void*) {
    g_linePoint = point;
    g_lineEndZ = endZ;
    Put<float>(colPoint, 0x08, g_colZ);
    return g_verticalHit;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    if (g_secondaryPos < g_secondaryCount)
        return g_secondaryQueue[g_secondaryPos++];
    return nullptr;
}
__attribute__((weak)) void StubAllocateMatrix(void* p)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* p) {
    ++g_allocateMatrix;
    static Raw matrix;
    std::memset(matrix.b, 0, sizeof(matrix.b));
    Put<void*>(p, 0x18, matrix.b);
}
__attribute__((weak)) void StubSimpleUpdateMatrix(const void*,
                                                  void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubSimpleUpdateMatrix(const void*,
                                                  void*) {}
__attribute__((weak)) void StubSimpleUpdateRw(const void*, void*)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void StubSimpleUpdateRw(const void*, void*) {
}
__attribute__((weak)) void StubMatrixUpdateRw(const void*, void*)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void StubMatrixUpdateRw(const void*, void*) {
}
__attribute__((weak)) void StubMatrixCopy(void*, const void*)
    asm("_ZN7CMatrixC1ERKS_");
__attribute__((weak)) void StubMatrixCopy(void*, const void*) {
    ++g_matrixCopy;
}
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void StubMatrixDtor(void*) { ++g_matrixDtor; }
__attribute__((weak)) void StubMatrixRotate(void*, float angle)
    asm("_ZN7CMatrix7RotateZEf");
__attribute__((weak)) void StubMatrixRotate(void*, float angle) {
    ++g_matrixRotate;
    g_lastRotate = angle;
}
__attribute__((weak)) void StubMatrixAssign(void*, const void*)
    asm("_ZN7CMatrixaSERKS_");
__attribute__((weak)) void StubMatrixAssign(void*, const void*) {
    ++g_matrixAssign;
}
__attribute__((weak)) void StubMatrixUpdate(void*, const void*)
    asm("_ZN7CMatrix12UpdateMatrixEP11RwMatrixTag");
__attribute__((weak)) void StubMatrixUpdate(void*, const void*) {
    ++g_matrixUpdate;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void* ped) { return ped; }
__attribute__((weak)) bool StubDropItem(void*)
    asm("_ZN4CPad16DropItemJustDownEv");
__attribute__((weak)) bool StubDropItem(void*) {
    return g_dropItem;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32) {
    ++g_requestModel;
    g_lastModel = model;
}
} // extern "C"

__attribute__((weak)) CVector StubMatrixMul(const void* matrix,
                                            const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixMul(const void* matrix,
                                            const CVector& vec) {
    return CVector(vec.x + Get<float>(matrix, 0x30),
                   vec.y + Get<float>(matrix, 0x34),
                   vec.z + Get<float>(matrix, 0x38));
}
__attribute__((weak)) CVector StubMultiply3x3(const void*,
                                              const CVector& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMultiply3x3(
    const void*, const CVector& vec) {
    return vec;
}

int main() {
    Raw entity, ped, pedMatrix;
    // --- ctor 1 / Clone / dtor (first time) ---
    Reset();
    MakeEntity(entity);
    CVector offset(1, 2, 3);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), &offset, 6,
            0x10, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), true);
        assert(task.GetTaskType() == 307);
        assert(task.m_pHoldEntity ==
               reinterpret_cast<CEntity*>(entity.b));
        assert(Near(task.m_vecAttachOffset.y, 2.0f));
        assert(task.m_bIsFirstTime && !task.m_bIsFinished);
        assert(task.m_bDontDropWhenAnimDone);
        assert(g_register == 1);
        assert(Get<uint64>(entity.b, 0x28) & 0x400);
        assert(task.CanThrowEntity());
        task.PlayAnim(static_cast<AnimationId>(9),
                      static_cast<AssocGroupId>(0x52));
        assert(task.m_nAnimId == 9 && task.m_nAnimGroup == 0x52);
        CTask* clone = task.Clone();
        auto* cloned =
            static_cast<CTaskSimpleHoldEntity*>(clone);
        assert(cloned->m_nAnimId == 9);
        assert(!cloned->m_bDontDropWhenAnimDone);
        assert(g_register == 2);
        delete clone;
        // First-time dtor: no entity cleanup.
        assert(g_cleanup == 0);
    }
    assert(g_cleanup == 0);
    // --- ctor 2 (names) + ctor 3 (block/hierarchy) ---
    Reset();
    MakeEntity(entity);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 1, 2,
            "animname", "blockname", 0x123);
        assert(task.m_nAnimId == 0xBF && task.m_nAnimGroup == 0);
        assert(task.m_nAnimFlags == 0x123);
        assert(std::strcmp(g_lastBlockName, "blockname") == 0);
        assert(std::strcmp(g_lastAnimName, "animname") == 0);
        assert(g_addRef == 1 && g_lastAddRef == 5);
        assert(task.m_pAnimHierarchy ==
               reinterpret_cast<CAnimBlendHierarchy*>(
                   g_hierarchy.b));
        CTask* clone = task.Clone(); // hierarchy path
        assert(g_addRef == 2);
        delete clone;
        assert(g_removeRef == 1 && g_lastRemoveRef == 5);
    }
    assert(g_removeRef == 2);
    // --- dtor after first time + anim detach ---
    Reset();
    MakeEntity(entity);
    Put<uint64>(entity.b, 0x28, 0x400);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0x10, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        task.m_bIsFirstTime = false;
        task.m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(
            NewAnim());
    }
    assert(g_cleanup == 1);
    assert(!(Get<uint64>(entity.b, 0x28) & 0x400));
    assert(Get<uint64>(entity.b, 0x28) & 0x800);
    assert(g_finishCb == 1);
    // --- MakeAbortable ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0x10, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        task.m_bIsFirstTime = false;
        auto* anim = NewAnim();
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 3, nullptr));
        assert(Near(Get<float>(anim, 0x34), -1.0f));
        assert(task.m_pAnim);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        assert(task.m_bIsFinished && !task.m_pAnim);
        assert(!task.m_pHoldEntity); // dropped
    }
    // --- DropEntity: non-object + state path ---
    Reset();
    MakeEntity(entity, 2);
    MakePed(ped, pedMatrix);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        task.DropEntity(reinterpret_cast<CPed*>(ped.b), true);
        assert(!task.m_pHoldEntity && g_cleanup == 1);
        assert(Get<void*>(entity.b, 0x180) == nullptr);
    }
    Reset();
    MakeEntity(entity);
    Put<int32>(entity.b, 0x64, 4); // bit 2
    Put<uint8>(entity.b, 0x1A0, 1);
    Put<uint64>(entity.b, 0x28, 0x81);
    noTempObjectsStub = 10;
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        task.DropEntity(reinterpret_cast<CPed*>(ped.b), true);
        assert(noTempObjectsStub == 11);
        assert(Get<uint8>(entity.b, 0x1A0) == 3);
        assert(!(Get<uint64>(entity.b, 0x28) & 0x81));
        assert(Get<void*>(entity.b, 0x180) == ped.b);
        assert(!task.m_pHoldEntity);
    }
    // --- DropEntity: throw + sound event + place ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    Put<uint32>(entity.b, 0x28, 0x40004);
    Put<uint8>(entity.b, 0x1A5, 0x20);
    Put<void*>(ped.b, 0x540, ped.b);
    g_slot14Result = true;
    std::srand(42);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        task.DropEntity(reinterpret_cast<CPed*>(ped.b), true);
        assert(g_entitySlot5 == 2); // false, then true
        assert(g_slot5Arg);
        assert(g_addMoving == 1 && g_removeMoving == 1);
        assert(g_eventAdd == 1);
        assert(Get<void*>(g_eventCopy, 0x18) == ped.b);
        assert(Near(Get<float>(g_eventCopy, 0x24), 60.0f));
        // Placed at ped pos, z = 3 - 1 - 0.5.
        assert(Near(Get<float>(entity.b, 0x08), 1.0f));
        assert(Near(Get<float>(entity.b, 0x10), 1.5f));
        assert(Near(Get<float>(entity.b, 0x68), 0.0f));
        assert(g_updateFrame == 1);
    }
    // --- FinishCB variants ---
    Reset();
    MakeEntity(entity);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), true);
        task.m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(
            NewAnim());
        CTaskSimpleHoldEntity::FinishAnimHoldEntityCB(
            task.m_pAnim, &task);
        assert(!task.m_pAnim && task.m_nAnimId == 0xBF);
        assert(task.m_nAnimGroup == 0 && !task.m_bIsFinished);
        assert(task.m_pHoldEntity);
    }
    {
        Derived task(reinterpret_cast<CEntity*>(entity.b), 308);
        task.m_bDontDropWhenAnimDone = false;
        auto* anim = NewAnim();
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        CTaskSimpleHoldEntity::FinishAnimHoldEntityCB(
            task.m_pAnim, &task);
        assert(!task.m_pHoldEntity && task.m_bIsFinished);
    }
    // --- StartAnim: hierarchy / group / not loaded ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, reinterpret_cast<CAnimBlock*>(animBlocksBuf),
            reinterpret_cast<CAnimBlendHierarchy*>(g_hierarchy.b),
            1);
        task.StartAnim(reinterpret_cast<CPed*>(ped.b));
        assert(g_blendHier == 1);
        assert(task.m_nAnimFlags == (1 | 0x414));
        assert(g_deleteCb == 1);
        assert(g_lastDeleteFn ==
               reinterpret_cast<void*>(
                   &CTaskSimpleHoldEntity::
                       FinishAnimHoldEntityCB));
    }
    Reset();
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        char* block = animBlocksBuf + 0x20 * 5;
        block[0x10] = 1;
        Put<void*>(assocGroupsBuf + 0x51 * 0x20, 0, block);
        task.StartAnim(reinterpret_cast<CPed*>(ped.b));
        assert(g_blendGroup == 1 && g_lastBlendGroup == 0x51);
        assert(g_addRef == 1 && g_lastAddRef == 5);
        assert(Get<uint16>(task.m_pAnim, 0x46) & 0x404);
        assert(g_deleteCb == 1);
    }
    Reset();
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x52), false);
        char* block = animBlocksBuf + 0x20 * 5;
        block[0x10] = 0;
        Put<void*>(assocGroupsBuf + 0x52 * 0x20, 0, block);
        task.StartAnim(reinterpret_cast<CPed*>(ped.b));
        assert(g_requestModel == 1);
        assert(g_lastModel == 5 + 0x63E7);
        assert(!task.m_pAnim && g_blendGroup == 0);
        block[0x10] = 1;
    }
    // --- ChoosePutDownHeight ---
    Reset();
    MakePed(ped, pedMatrix);
    {
        Derived task(nullptr, 309);
        g_verticalHit = false;
        task.ChoosePutDownHeight(
            reinterpret_cast<CPed*>(ped.b));
        assert(task.m_nAnimGroup == 0x51);
        assert(Near(task.threshold, 0.6f));
        assert(Near(g_linePoint.y, 2.65f));
        assert(Near(g_lineEndZ, g_linePoint.z - 1.5f));
        g_verticalHit = true;
        g_colZ = 2.9f; // >= pedZ-0.2
        task.ChoosePutDownHeight(
            reinterpret_cast<CPed*>(ped.b));
        assert(task.m_nAnimGroup == 0x53);
        assert(Near(task.threshold, 0.43333334f));
        g_colZ = 2.5f; // >= pedZ-0.7
        task.ChoosePutDownHeight(
            reinterpret_cast<CPed*>(ped.b));
        assert(task.m_nAnimGroup == 0x52);
        assert(Near(task.threshold, 0.36666667f));
        g_colZ = 0.0f;
        task.ChoosePutDownHeight(
            reinterpret_cast<CPed*>(ped.b));
        assert(task.m_nAnimGroup == 0x51);
    }
    // --- ProcessPed first time + drop-item PutDown ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    Put<float>(ped.b, 0x6C4, 0.25f);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), nullptr, 6,
            0, static_cast<AnimationId>(0xBF),
            static_cast<AssocGroupId>(0x51), false);
        assert(!task.ProcessPed(
            reinterpret_cast<CPed*>(ped.b)));
        assert(!task.m_bIsFirstTime);
        assert(!(Get<uint64>(entity.b, 0x28) & 1));
        assert(Get<int32>(entity.b, 0x64) & 0x02000000);
        // No matrix: heading = entity+0x14 (0) - ped heading.
        assert(Near(task.m_fHeadingOffset, -0.25f));
        // Player drops item -> PutDown script event.
        g_isPlayer = true;
        g_dropItem = true;
        assert(!task.ProcessPed(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_scriptEvent == 1 && g_scriptType == 3);
        assert(CTaskSimpleHoldEntity::m_nPutDownTimer == 2000);
        char* putDown = static_cast<char*>(g_scriptTask);
        assert(Get<uint8>(putDown, 0x24) == 6);
        assert(Get<uint8>(putDown, 0x25) == 1);
        assert(Get<int32>(putDown, 0x2C) == 0xBF);
        assert(Near(Get<float>(putDown, 0x58), 0.6f));
        assert(Get<void*>(putDown, 0) ==
               putDownVTable + 0x10);
        std::free(putDown);
    }
    // --- ProcessPed PutDown steals from secondary ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    {
        CTaskSimpleHoldEntity other(
            reinterpret_cast<CEntity*>(entity.b), &offset, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x52), false);
        Derived task(nullptr, 309);
        task.m_nAnimGroup = static_cast<AssocGroupId>(0);
        g_secondaryQueue[0] = &other;
        g_secondaryQueue[1] = &other;
        g_secondaryCount = 2; // then nullptr in type phase
        g_verticalHit = true;
        g_colZ = 2.9f;
        assert(!task.ProcessPed(
            reinterpret_cast<CPed*>(ped.b)));
        assert(task.m_pHoldEntity ==
               reinterpret_cast<CEntity*>(entity.b));
        assert(!other.m_pHoldEntity);
        assert(task.m_nAnimId == 0x13F);
        assert(task.m_nAnimGroup == 0x53);
        assert(Near(task.threshold, 0.43333334f));
        assert(g_blendGroup == 1); // StartAnim in anim phase
    }
    // --- ProcessPed PickUp nudge ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    Raw entityMatrix;
    std::memset(entityMatrix.b, 0, sizeof(entityMatrix.b));
    Put<float>(entityMatrix.b, 0x30, 2.0f);
    Put<float>(entityMatrix.b, 0x34, 4.0f);
    Put<float>(entityMatrix.b, 0x38, 3.0f);
    Put<void*>(entity.b, 0x18, entityMatrix.b);
    {
        Derived task(reinterpret_cast<CEntity*>(entity.b), 308);
        task.m_bIsFirstTime = false;
        task.target = CVector(1, 0, 0);
        auto* anim = NewAnim();
        Put<float>(anim, 0x38, 1.0f); // >= threshold
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        assert(!task.ProcessPed(
            reinterpret_cast<CPed*>(ped.b)));
        // world (3,4,3), ped (1,2,3): diff (2,2,0)
        assert(Near(Get<float>(ped.b, 0x634), 0.2f));
        assert(Near(Get<float>(ped.b, 0x638), 0.2f));
        assert(Near(Get<float>(ped.b, 0x6C8),
                    std::atan2(-1.0f, 2.0f)));
    }
    // --- SetPedPosition gates + ped-pos copy ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    {
        Derived task(reinterpret_cast<CEntity*>(entity.b), 308);
        assert(!task.SetPedPosition(
            reinterpret_cast<CPed*>(ped.b))); // no anim
        auto* anim = NewAnim();
        Put<float>(anim, 0x38, 1.0f);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        assert(task.SetPedPosition(
            reinterpret_cast<CPed*>(ped.b)));
        assert(Near(Get<float>(entity.b, 0x08), 1.0f));
        assert(Near(Get<float>(entity.b, 0x10), 3.0f));
        assert(g_updateFrame == 1);
    }
    {
        Derived task(reinterpret_cast<CEntity*>(entity.b), 309);
        task.m_bIsFirstTime = false;
        assert(!task.SetPedPosition(
            reinterpret_cast<CPed*>(ped.b))); // drops
        assert(!task.m_pHoldEntity);
    }
    // --- SetPedPosition bone paths ---
    Reset();
    MakeEntity(entity);
    MakePed(ped, pedMatrix);
    Put<uint8>(ped.b, 0x58D, 4);
    Put<void*>(ped.b, 0x598 + 6 * 8, g_boneNode.b);
    Put<int32>(g_boneNode.b, 0x18, 99);
    char* boneMatrix = g_boneMatrices.b + 2 * 0x40;
    Put<float>(boneMatrix, 0x30, 10.0f);
    Put<float>(boneMatrix, 0x34, 20.0f);
    Put<float>(boneMatrix, 0x38, 30.0f);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), &offset, 6,
            0x10, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        assert(task.SetPedPosition(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_transformPoints == 1 && g_matrixUpdate == 1);
        void* matrix = Get<void*>(entity.b, 0x18);
        assert(matrix);
        assert(Near(Get<float>(matrix, 0x30), 11.0f));
        assert(Near(Get<float>(matrix, 0x38), 33.0f));
    }
    Reset();
    MakeEntity(entity);
    Put<uint8>(ped.b, 0x58D, 4);
    {
        CTaskSimpleHoldEntity task(
            reinterpret_cast<CEntity*>(entity.b), &offset, 6,
            0, static_cast<AnimationId>(7),
            static_cast<AssocGroupId>(0x51), false);
        task.m_fHeadingOffset = 0.5f;
        assert(task.SetPedPosition(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_matrixCopy == 1 && g_matrixAssign == 1);
        assert(g_matrixDtor == 1 && g_matrixRotate == 1);
        assert(Near(g_lastRotate, 0.5f));
        void* matrix = Get<void*>(entity.b, 0x18);
        assert(matrix);
        assert(Near(Get<float>(matrix, 0x30), 11.0f));
    }
    std::printf("test_task_simple_hold_entity OK\n");
    return 0;
}
