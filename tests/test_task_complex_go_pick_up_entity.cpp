// Host tests for CTaskComplexGoPickUpEntity
// (source/game/Task/TaskComplexGoPickUpEntity.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front), the rest are strong and live
// only here. No libc/libm/std::/global new/delete stubs.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexGoPickUpEntity.h"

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

Raw g_entity, g_entityMatrix, g_ped, g_pedMatrix, g_intel, g_sub;
Raw g_modelInfo, g_col, g_rw, g_frame, g_pad;
void* g_entityVtable[16];
void* g_subVtable[16];
int g_subType = 903;
int g_entitySlot5 = 0, g_subAbort = 0;
int g_register = 0, g_cleanUp = 0;
int g_addRef = 0, g_removeRef = 0, g_lastRefIndex = -1;
int g_requestModel = 0, g_lastModel = 0, g_lastModelFlags = 0;
const char* g_blockName = "block";
void* g_blockByName = nullptr;
int g_allocateMatrix = 0, g_updateMatrix = 0;
int g_setRotate = 0;
float g_lastRotate = 0.0f;
int g_matrixRw = 0, g_transformRw = 0;
void* g_secondary = nullptr;
int g_setSecondary = 0;
void* g_lastSecondaryTask = nullptr;
int g_goTo = 0, g_achieve = 0;
CVector g_goToTarget;
float g_achieveHeading = 0.0f;
int g_walkLR = 0, g_walkUD = 0;
bool g_jump = false, g_sprint = false;
float g_stickAngle = 0.0f;
int g_fence = 0, g_serializeError = 0;
std::vector<uint8> g_saveBytes, g_loadBytes;
std::size_t g_loadPos = 0;
int g_poolRef = 7;
void* g_poolEntity = nullptr;

int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    ++g_subAbort;
    return true;
}
void FakeEntitySlot5(void*, int32) { ++g_entitySlot5; }

void ResetFakes() {
    g_subType = 903;
    g_entitySlot5 = g_subAbort = 0;
    g_register = g_cleanUp = 0;
    g_addRef = g_removeRef = 0;
    g_lastRefIndex = -1;
    g_requestModel = 0;
    g_blockByName = nullptr;
    g_allocateMatrix = g_updateMatrix = 0;
    g_setRotate = 0;
    g_matrixRw = g_transformRw = 0;
    g_secondary = nullptr;
    g_setSecondary = 0;
    g_lastSecondaryTask = nullptr;
    g_goTo = g_achieve = 0;
    g_walkLR = g_walkUD = 0;
    g_jump = g_sprint = false;
    g_stickAngle = 0.0f;
    g_fence = g_serializeError = 0;
    g_saveBytes.clear();
    g_loadBytes.clear();
    g_loadPos = 0;
    g_poolRef = 7;
    g_poolEntity = g_entity.b;
    for (Raw* r : {&g_entity, &g_entityMatrix, &g_ped, &g_pedMatrix,
                   &g_intel, &g_sub, &g_modelInfo, &g_col, &g_rw,
                   &g_frame, &g_pad})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& s : g_entityVtable)
        s = nullptr;
    for (void*& s : g_subVtable)
        s = nullptr;
    g_entityVtable[5] = reinterpret_cast<void*>(&FakeEntitySlot5);
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_entity.b, 0, g_entityVtable);
    Put<void*>(g_entity.b, 0x18, g_entityMatrix.b);
    Put<int16>(g_entity.b, 0x32, 3);
    Put<void*>(g_modelInfo.b, 0x30, g_col.b);
    // bounds min (-1,-2,-0.5) max (3,1,2): wide
    Put<CVector>(g_col.b, 0, CVector(-1, -2, -0.5f));
    Put<CVector>(g_col.b, 0xC, CVector(3, 1, 2));
    // identity basis, entity at origin
    Put<CVector>(g_entityMatrix.b, 0, CVector(1, 0, 0));
    Put<CVector>(g_entityMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_entityMatrix.b, 0x20, CVector(0, 0, 1));
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 10, 0));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() { return reinterpret_cast<CEntity*>(g_entity.b); }
using Task = CTaskComplexGoPickUpEntity;
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
char theCamera[0x200] asm("TheCamera");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
void* modelInfoPtrs[16] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
char animBlocks[0x20 * 8] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
char assocGroupsRaw[0x20 * 0x60];
void* animAssocGroups asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE") =
    assocGroupsRaw;
__attribute__((weak)) char vtHold[0x80]
    asm("_ZTV21CTaskSimpleHoldEntity");
char vtPickUp[0x80] asm("_ZTV23CTaskSimplePickUpEntity");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) { ++g_register; }
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) { ++g_cleanUp; }
__attribute__((weak)) void StubRemoveRef(int32)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32 i) {
    ++g_removeRef;
    g_lastRefIndex = i;
}
__attribute__((weak)) void StubAddRef(int32)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32 i) {
    ++g_addRef;
    g_lastRefIndex = i;
}
__attribute__((weak)) const char* StubBlockName(int32)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
__attribute__((weak)) const char* StubBlockName(int32) {
    return g_blockName;
}
__attribute__((weak)) void* StubAnimBlock(const char*)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubAnimBlock(const char*) {
    return g_blockByName;
}
__attribute__((weak)) void StubAllocateMatrix(void* e)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* e) {
    ++g_allocateMatrix;
    Put<void*>(e, 0x18, g_entityMatrix.b);
}
__attribute__((weak)) void StubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void*, void*) {
    ++g_updateMatrix;
}
__attribute__((weak)) void StubTransformRw(const void*, void*)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void StubTransformRw(const void*, void*) {
    ++g_transformRw;
}
__attribute__((weak)) void StubSetRotate(void*, float a)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
__attribute__((weak)) void StubSetRotate(void*, float a) {
    ++g_setRotate;
    g_lastRotate = a;
}
__attribute__((weak)) void StubMatrixRw(const void*, void*)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void StubMatrixRw(const void*, void*) {
    ++g_matrixRw;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void*, void* t, int32)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void*, void* t, int32) {
    ++g_setSecondary;
    g_lastSecondaryTask = t;
}
__attribute__((weak)) void* StubGetColModel(void*)
    asm("_ZN7CEntity11GetColModelEv");
__attribute__((weak)) void* StubGetColModel(void*) { return g_col.b; }
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void*) { return g_pad.b; }
__attribute__((weak)) int32 StubWalkLR(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
__attribute__((weak)) int32 StubWalkLR(void*) { return g_walkLR; }
__attribute__((weak)) int32 StubWalkUD(void*)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
__attribute__((weak)) int32 StubWalkUD(void*) { return g_walkUD; }
__attribute__((weak)) bool StubJump(void*)
    asm("_ZN4CPad12JumpJustDownEv");
__attribute__((weak)) bool StubJump(void*) { return g_jump; }
__attribute__((weak)) bool StubSprint(void*)
    asm("_ZN4CPad14SprintJustDownEv");
__attribute__((weak)) bool StubSprint(void*) { return g_sprint; }
__attribute__((weak)) float StubAngle(float, float, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float, float, float, float) {
    return g_stickAngle;
}
__attribute__((weak)) void StubRequestModel(int32 m, int32 f)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 m, int32 f) {
    ++g_requestModel;
    g_lastModel = m;
    g_lastModelFlags = f;
}
__attribute__((weak)) void StubGoTo(void*, int32, const CVector& t,
                                    float, float, bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
__attribute__((weak)) void StubGoTo(void*, int32, const CVector& t,
                                    float, float, bool, bool) {
    ++g_goTo;
    g_goToTarget = t;
}
__attribute__((weak)) void StubAchieve(void*, float h, float, float)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
__attribute__((weak)) void StubAchieve(void*, float h, float, float) {
    ++g_achieve;
    g_achieveHeading = h;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_loadBytes.data() + g_loadPos, size);
    g_loadPos += size;
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32) { return g_poolEntity; }
__attribute__((weak)) void* StubGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32) {
    return g_poolEntity;
}
__attribute__((weak)) void* StubGetObject(int32)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32) {
    return g_poolEntity;
}
} // extern "C"
__attribute__((weak)) CVector StubMatrixMul(const void* m,
                                             const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixMul(const void* m,
                                             const CVector& v) {
    const CVector pos = Get<CVector>(m, 0x30);
    return CVector(v.x + pos.x, v.y + pos.y, v.z + pos.z);
}

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fence; }
void StubSerializeError(int32, int32) asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeError; }
int32 StubPoolPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubPoolPedRef(void*) { return g_poolRef; }
int32 StubPoolVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubPoolVehicleRef(void*) { return g_poolRef; }
int32 StubPoolObjRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubPoolObjRef(void*) { return g_poolRef; }
} // extern "C"

namespace {
void PushLoad(int32 v) {
    const uint8* p = reinterpret_cast<const uint8*>(&v);
    g_loadBytes.insert(g_loadBytes.end(), p, p + 4);
}
int32 SavedInt(std::size_t i) {
    int32 v;
    std::memcpy(&v, g_saveBytes.data() + i * 4, 4);
    return v;
}
} // namespace

int main() {
    modelInfoPtrs[3] = g_modelInfo.b;
    std::memset(theCamera, 0, sizeof(theCamera));

    // ctor / clone / type / dtor
    ResetFakes();
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        assert(g_register == 1);
        assert(task.GetTaskType() == 310);
        assert(Near(task.m_vecOffset.x, -999.0f));
        assert(Near(task.m_vecTarget.x, -999.0f));
        assert(task.m_nStartTime == 0 && !task.m_bAnimBlockRef);
        assert(Task::MAX_GOTO_TIME == 5000);
        assert(Task::MAX_PICKUP_TIME == 8000);
        CTask* clone = task.Clone();
        assert(clone && clone->GetTaskType() == 310);
        assert(g_register == 2);
        delete clone;
        assert(g_cleanUp == 1);
    }
    assert(g_cleanUp == 2);
    // dtor removes anim block ref (block index 2)
    ResetFakes();
    std::memset(assocGroupsRaw, 0, sizeof(assocGroupsRaw));
    Put<void*>(assocGroupsRaw, 0x51 * 0x20, animBlocks + 0x40);
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        task.m_bAnimBlockRef = true;
    }
    assert(g_removeRef == 1 && g_lastRefIndex == 2);

    // CreateFirst: null entity
    ResetFakes();
    {
        Task task(nullptr, static_cast<AssocGroupId>(0));
        assert(task.CreateFirstSubTask(Ped()) == nullptr);
        assert(task.CreateNextSubTask(Ped()) == nullptr);
    }
    // CreateFirst: wide bounds, heading via matrix, target mix
    ResetFakes();
    timerMs = 4242;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub && g_goTo == 1);
        assert(task.m_nStartTime == 4242);
        assert(g_setRotate == 1 && Near(g_lastRotate, 0.0f));
        assert(Near(task.m_vecOffset.x, -0.2f));
        assert(Near(task.m_vecOffset.y, 1.8f)); // -0.2 - min.y
        assert(Near(task.m_vecOffset.z, 0.5f)); // -min.z
        // dx=0,dy=10: dotRight=0,mix=0 -> y=min.y-0.4, z=max.z+1
        assert(Near(task.m_vecTarget.x, 0.0f));
        assert(Near(task.m_vecTarget.y, -2.4f));
        assert(Near(task.m_vecTarget.z, 3.0f));
        assert(Near(g_goToTarget.y, -2.4f));
        std::free(sub);
    }
    // CreateFirst: tall bounds, no matrix -> simple heading,
    // object reset + slot5, rw update, target x branch
    ResetFakes();
    Put<CVector>(g_col.b, 0xC, CVector(1, 3, 2)); // tall
    Put<void*>(g_entity.b, 0x18, nullptr);
    Put<uint8>(g_entity.b, 0x5A, 4); // object
    Put<int32>(g_entity.b, 0x68, 9);
    Put<void*>(g_entity.b, 0x20, g_rw.b);
    Put<void*>(g_rw.b, 0x8, g_frame.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(10, 0, -5));
    Put<CVector>(g_entity.b, 0x8, CVector(0, 0, 0));
    Put<CVector>(g_entityMatrix.b, 0x10, CVector(0, 0, 1)); // up
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub);
        // atan2(-10, 0) - pi/2 = -pi
        assert(Near(Get<float>(g_entity.b, 0x14), -3.1415927f));
        assert(g_allocateMatrix >= 1 && g_updateMatrix >= 1);
        assert(Get<int32>(g_entity.b, 0x68) == 0);
        assert(g_entitySlot5 == 1);
        assert(g_transformRw == 1); // matrix not allocated yet
        // dx=10,dz=-5 identity: dotRight=10, mix=5 -> x=max.x+0.4
        assert(Near(task.m_vecTarget.x, 1.4f));
        assert(Near(task.m_vecTarget.y, 0.0f));
        std::free(sub);
    }
    // CreateFirst: square bounds, at.z < 0.9 reorients by up
    ResetFakes();
    Put<CVector>(g_col.b, 0xC, CVector(1, 1, 2));
    Put<CVector>(g_entityMatrix.b, 0x20, CVector(0, 0.8f, 0.5f));
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub && g_setRotate == 1);
        assert(Near(g_lastRotate, 0.0f)); // atan2(-0, 1)
        std::free(sub);
    }

    // CreateNext: 903 -> achieve heading
    ResetFakes();
    g_subType = 903;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub && g_achieve == 1);
        // entity (0,0) ped (0,10): atan2(-0,-10)=-pi
        assert(Near(g_achieveHeading, -3.1415927f));
        std::free(sub);
    }
    // CreateNext: 902 -> pick-up, group stays 0x51 (ped high)
    ResetFakes();
    g_subType = 902;
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 5));
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_vecOffset = CVector(1, 2, 3);
        task.m_vecTarget = CVector(4, 5, 6);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub);
        assert(Get<void*>(sub, 0) == vtPickUp + 0x10);
        assert(Get<int32>(sub, 0x2C) == 0x13D);
        assert(Get<int32>(sub, 0x30) == 0x51);
        assert(Near(Get<float>(sub, 0x58), 0.6f));
        assert(Near(Get<CVector>(sub, 0x5C).y, 5.0f));
        assert(Get<uint16>(sub, 0x24) == 0x106);
        // heading/flags unwritten (0xAB fill)
        assert(Get<uint32>(sub, 0x28) == 0xABABABABu);
        assert(Get<uint32>(sub, 0x34) == 0xABABABABu);
        assert((Get<uint64>(g_entity.b, 0x28) & 0x400) != 0);
        std::free(sub);
    }
    // CreateNext: 902 group adjust low / mid
    for (int i = 0; i < 2; ++i) {
        ResetFakes();
        g_subType = 902;
        // entity z=0, min.z=-0.5: ped z -1 -> 0x53, 0 -> 0x52
        Put<CVector>(g_pedMatrix.b, 0x30,
                     CVector(0, 0, i == 0 ? -1.0f : 0.0f));
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub);
        assert(Get<int32>(sub, 0x30) == (i == 0 ? 0x53 : 0x52));
        assert(Near(Get<float>(sub, 0x58),
                    i == 0 ? 0.2f : 0.26666668f));
        std::free(sub);
    }
    // CreateNext: 308 -> hold secondary; occupied -> nullptr
    ResetFakes();
    g_subType = 308;
    timerMs = 777;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        assert(task.m_nStartTime == 777);
        assert(g_setSecondary == 1 && g_lastSecondaryTask);
        void* hold = g_lastSecondaryTask;
        assert(Get<void*>(hold, 0) == vtHold + 0x10);
        assert(Get<int32>(hold, 0x2C) == 0x13E);
        assert(Get<int32>(hold, 0x30) == 0x51);
        std::free(hold);
        g_secondary = g_sub.b;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        assert(g_setSecondary == 1);
    }
    // CreateNext: other type
    ResetFakes();
    g_subType = 999;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task.CreateNextSubTask(Ped()) == nullptr);
    }

    // Control: anim block loaded -> AddRef; not loaded -> request
    ResetFakes();
    std::memset(assocGroupsRaw, 0, sizeof(assocGroupsRaw));
    std::memset(animBlocks, 0, sizeof(animBlocks));
    Put<void*>(assocGroupsRaw, 0x51 * 0x20, animBlocks + 0x40);
    animBlocks[0x40 + 0x10] = 1;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_addRef == 1 && g_lastRefIndex == 2);
        assert(task.m_bAnimBlockRef);
    }
    ResetFakes();
    std::memset(assocGroupsRaw, 0, sizeof(assocGroupsRaw));
    Put<void*>(assocGroupsRaw, 0x51 * 0x20, animBlocks + 0x40);
    animBlocks[0x40 + 0x10] = 0;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_requestModel == 1);
        assert(g_lastModel == 2 + 0x63E7 && g_lastModelFlags == 8);
        assert(!task.m_bAnimBlockRef);
    }
    // Control: block resolved by name when assoc group empty
    ResetFakes();
    std::memset(assocGroupsRaw, 0, sizeof(assocGroupsRaw));
    g_blockByName = animBlocks + 0x20;
    animBlocks[0x20 + 0x10] = 1;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_addRef == 1 && g_lastRefIndex == 1);
    }

    // Control 308: timeout aborts; anim/finished keep
    ResetFakes();
    g_subType = 308;
    timerMs = 1000 + 8001;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_nStartTime = 1000;
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_subAbort == 1);
        Put<void*>(g_sub.b, 0x50, g_pad.b); // anim playing
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
        Put<void*>(g_sub.b, 0x50, nullptr);
        Put<uint8>(g_sub.b, 0x48, 1); // finished
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
        Put<uint8>(g_sub.b, 0x48, 0);
        timerMs = 1000 + 8000; // boundary: not yet
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
    }
    // Control 903: timeout aborts; other type keeps
    ResetFakes();
    g_subType = 903;
    timerMs = 1000 + 5001;
    {
        Task task(Entity(), static_cast<AssocGroupId>(0));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_nStartTime = 1000;
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_subAbort == 1);
        g_subType = 999;
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
    }
    // Control 903 player input: jump aborts, small stick keeps,
    // large stick away from heading aborts, aligned keeps
    ResetFakes();
    g_subType = 903;
    timerMs = 2000;
    Put<void*>(g_ped.b, 0x540, g_pad.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<float>(g_sub.b, 0x1C, 0.0f);
    Put<float>(g_sub.b, 0x20, 10.0f); // heading 0
    {
        Task task(Entity(), static_cast<AssocGroupId>(0));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_nStartTime = 1000;
        g_jump = true;
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_subAbort == 1);
        g_jump = false;
        g_walkUD = 10; // magnitude 10/128 <= 0.75
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
        g_walkUD = 200; // magnitude > 0.75
        g_stickAngle = 2.0f; // > pi/4 from heading
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_subAbort == 2);
        g_stickAngle = 0.1f;
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
        // wrap: stick 2pi-0.1 vs heading 0 -> -0.1 after wrap
        g_stickAngle = 6.1831855f;
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
    }

    // Serialize: object entity, null entity, other type
    ResetFakes();
    Put<uint8>(g_entity.b, 0x5A, 4);
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        task.Serialize();
        assert(g_saveBytes.size() == 16);
        assert(SavedInt(0) == 310 && SavedInt(1) == 4);
        assert(SavedInt(2) == 7 && SavedInt(3) == 0x51);
    }
    ResetFakes();
    {
        Task task(nullptr, static_cast<AssocGroupId>(0x52));
        task.Serialize();
        assert(g_saveBytes.size() == 12);
        assert(SavedInt(1) == 0 && SavedInt(2) == 0x52);
    }
    ResetFakes();
    Put<uint8>(g_entity.b, 0x5A, 1); // no pool ref saved
    {
        Task task(Entity(), static_cast<AssocGroupId>(0x51));
        task.Serialize();
        assert(g_saveBytes.size() == 12);
        assert(SavedInt(1) == 1 && SavedInt(2) == 0x51);
    }
    // CreateTask: object ref, -1 ref, unknown type
    ResetFakes();
    PushLoad(4);
    PushLoad(7);
    PushLoad(0x51);
    {
        CTask* task = Task::CreateTask();
        assert(task && task->GetTaskType() == 310);
        assert(static_cast<Task*>(task)->m_pEntity == Entity());
        delete task;
    }
    ResetFakes();
    PushLoad(3);
    PushLoad(-1);
    PushLoad(0x52);
    {
        CTask* task = Task::CreateTask();
        assert(task);
        assert(static_cast<Task*>(task)->m_pEntity == nullptr);
        delete task;
    }
    ResetFakes();
    PushLoad(9);
    PushLoad(0x53);
    {
        CTask* task = Task::CreateTask();
        assert(task);
        assert(static_cast<Task*>(task)->m_pEntity == nullptr);
        assert(static_cast<Task*>(task)->m_nAnimGroup == 0x53);
        delete task;
    }

    std::printf("test_task_complex_go_pick_up_entity: OK\n");
    return 0;
}
