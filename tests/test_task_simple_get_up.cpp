// Host tests for CTaskSimpleGetUp
// (source/game/Task/TaskSimpleGetUp.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), base /
// not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: stubs and
// no vtable/typeinfo stub for this class (base typeinfo only,
// like the other task tests); malloc/free are real.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Core/Timer.h"
#include "game/Task/TaskSimpleGetUp.h"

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
const uint64 kBit35 = uint64(0x800000000);
const uint64 kBit20 = uint64(0x100000);

Raw g_clump, g_matrix, g_pad, g_holder, g_hierarchy;
Raw g_anims[16];
int g_animCount = 0;
void* NewAnim(float duration = 4.0f, float time = 0.0f) {
    Raw& anim = g_anims[g_animCount++ % 16];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<void*>(anim.b, 0x28, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x18, duration);
    Put<float>(anim.b, 0x38, time);
    return anim.b;
}

void* g_vehicleResult = nullptr;
bool g_vehicleValid = true;
bool g_isPlayer = false;
void* g_firstAssoc = nullptr;
int g_blendCalls = 0, g_blendGroup = -1, g_blendId = -1;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
int g_finishCb = 0;
void* g_lastFinishAnim = nullptr;
void* g_lastFinishFn = nullptr;
void* g_lastFinishData = nullptr;
int g_setPedStateCalls = 0, g_setPedStateArg = -1;
int g_allocMatrixCalls = 0, g_updateMatrixCalls = 0;
void* g_updateTransform = nullptr;
void* g_updateMatrix = nullptr;
int g_colCalls = 0, g_colResult = 0;
void* g_colArgs[6] = {};
bool g_colFlag = true;
std::string g_order;
void* g_calcEntity = nullptr;
float g_calcDamage = 0;
int g_calcWeapon = -1, g_calcPiece = -1;
bool g_calcArg = true;
void* g_eventInflictor = nullptr;
uint32 g_eventTime = 0;
int g_eventWeapon = -1, g_eventPiece = -1;
int g_eventHitDir = -1;
bool g_eventJumped = true, g_eventWitnessed = false;
bool g_affects = true;
void* g_computeResponse = nullptr;
void* g_eventPtr = nullptr;
bool g_computeArg = false;
void* g_groupArg = nullptr;
bool g_groupFlag = true;
int g_groupEventByte4A = -1;
int g_fence = 0;
std::vector<char> g_saved;
int g_serializeError[2] = {0, 0};

void Reset() {
    g_animCount = 0;
    std::memset(g_hierarchy.b, 0, sizeof(g_hierarchy.b));
    g_vehicleResult = nullptr;
    g_vehicleValid = true;
    g_isPlayer = false;
    g_firstAssoc = nullptr;
    g_blendCalls = 0;
    g_blendGroup = g_blendId = -1;
    g_blendDelta = 0;
    g_blendResult = nullptr;
    g_finishCb = 0;
    g_lastFinishAnim = g_lastFinishFn = g_lastFinishData = nullptr;
    g_setPedStateCalls = 0;
    g_setPedStateArg = -1;
    g_allocMatrixCalls = g_updateMatrixCalls = 0;
    g_updateTransform = g_updateMatrix = nullptr;
    g_colCalls = 0;
    g_colResult = 0;
    std::memset(g_colArgs, 0, sizeof(g_colArgs));
    g_colFlag = true;
    g_order.clear();
    g_calcEntity = nullptr;
    g_calcDamage = 0;
    g_calcWeapon = g_calcPiece = -1;
    g_calcArg = true;
    g_eventInflictor = nullptr;
    g_eventTime = 0;
    g_eventWeapon = g_eventPiece = g_eventHitDir = -1;
    g_eventJumped = true;
    g_eventWitnessed = false;
    g_affects = true;
    g_computeResponse = g_eventPtr = nullptr;
    g_computeArg = false;
    g_groupArg = nullptr;
    g_groupFlag = true;
    g_groupEventByte4A = -1;
    g_fence = 0;
    g_saved.clear();
    g_serializeError[0] = g_serializeError[1] = 0;
    CTimer::m_snTimeInMilliseconds = 0;
    CTimer::ms_fTimeStep = 0.0f;
    CTimer::m_FrameCounter = 0;
}

void SetupPed(Raw& ped) {
    std::memset(ped.b, 0, sizeof(ped.b));
    Put<void*>(ped.b, 0x18, g_matrix.b);
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<void*>(ped.b, 0x538, g_holder.b);
    Put<int16>(ped.b, 0x32, 7);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
void* modelInfoPtrs[64] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) float CTimer::ms_fTimeStep = 0.0f;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;

// --- strong stubs (base / not yet reversed) ---------------------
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void* StubClearOfCars(const void*)
    asm("_ZN13CPedPlacement21IsPositionClearOfCarsEPK4CPed");
void* StubClearOfCars(const void*) { return g_vehicleResult; }
bool StubVehicleValid(void*)
    asm("_Z21IsVehiclePointerValidP8CVehicle");
bool StubVehicleValid(void*) { return g_vehicleValid; }
void StubCalcCtor(void*, const void* entity, float damage,
                  int32 weapon, int32 piece, bool arg)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void StubCalcCtor(void*, const void* entity, float damage,
                  int32 weapon, int32 piece, bool arg) {
    g_order += 'C';
    g_calcEntity = const_cast<void*>(entity);
    g_calcDamage = damage;
    g_calcWeapon = weapon;
    g_calcPiece = piece;
    g_calcArg = arg;
}
void StubCompute(void*, void*, void* response, bool arg)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void StubCompute(void*, void*, void* response, bool arg) {
    g_order += 'P';
    g_computeResponse = response;
    g_computeArg = arg;
}
void StubCalcDtor(void*)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void StubCalcDtor(void*) { g_order += 'c'; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSetFinish(void* anim, void* fn,
                                         void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinish(void* anim, void* fn,
                                         void* data) {
    ++g_finishCb;
    g_lastFinishAnim = anim;
    g_lastFinishFn = fn;
    g_lastFinishData = data;
}
__attribute__((weak)) void StubAllocateMatrix(void*)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* p) {
    ++g_allocMatrixCalls;
    Put<void*>(p, 0x18, g_matrix.b);
}
__attribute__((weak)) void StubUpdateMatrix(const void* t, void* m)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void* t, void* m) {
    ++g_updateMatrixCalls;
    g_updateTransform = const_cast<void*>(t);
    g_updateMatrix = m;
}
__attribute__((weak)) int32 StubProcessCol(
    const void* a, void* b, const void* c, void* d, void* e,
    void* f, float* g, bool flag)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
__attribute__((weak)) int32 StubProcessCol(
    const void* a, void* b, const void* c, void* d, void* e,
    void* f, float* g, bool flag) {
    ++g_colCalls;
    g_colArgs[0] = const_cast<void*>(a);
    g_colArgs[1] = b;
    g_colArgs[2] = const_cast<void*>(c);
    g_colArgs[3] = d;
    g_colArgs[4] = e;
    g_colArgs[5] = f;
    assert(g == nullptr);
    g_colFlag = flag;
    return g_colResult;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubFirstAssoc(void*, uint32 flags)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
__attribute__((weak)) void* StubFirstAssoc(void*, uint32 flags) {
    assert(flags == 0x800);
    return g_firstAssoc;
}
__attribute__((weak)) void* StubBlend(void*, int32 group, int32 id,
                                      float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int32 group, int32 id,
                                      float delta) {
    ++g_blendCalls;
    g_blendGroup = group;
    g_blendId = id;
    g_blendDelta = delta;
    g_blendResult = NewAnim();
    return g_blendResult;
}
__attribute__((weak)) void StubSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void*, int32 state) {
    ++g_setPedStateCalls;
    g_setPedStateArg = state;
}
__attribute__((weak)) void* StubGetPad(int32 pad)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32 pad) {
    assert(pad == 0);
    return g_pad.b;
}
__attribute__((weak)) void StubEventCtor(
    void* self, void* inflictor, uint32 time, int32 weapon,
    int32 piece, uint8 hitDir, bool jumped, bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
__attribute__((weak)) void StubEventCtor(
    void* self, void* inflictor, uint32 time, int32 weapon,
    int32 piece, uint8 hitDir, bool jumped, bool witnessed) {
    g_order += 'E';
    std::memset(self, 0, 0x50);
    g_eventPtr = self;
    g_eventInflictor = inflictor;
    g_eventTime = time;
    g_eventWeapon = weapon;
    g_eventPiece = piece;
    g_eventHitDir = hitDir;
    g_eventJumped = jumped;
    g_eventWitnessed = witnessed;
}
__attribute__((weak)) bool StubAffects(const void*, void*)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
__attribute__((weak)) bool StubAffects(const void*, void*) {
    g_order += 'A';
    return g_affects;
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN12CEventDamageD1Ev");
__attribute__((weak)) void StubEventDtor(void*) { g_order += 'e'; }
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool arg)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool arg) {
    g_order += 'G';
    g_groupArg = group;
    g_groupFlag = arg;
    g_groupEventByte4A = Get<uint8>(event, 0x4A);
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
} // extern "C"

namespace {
// Fake CEvent with vtable slots 2/3.
int32 g_eventType = 9, g_eventPriority = 0;
int32 FakeGetType(const void*) { return g_eventType; }
int32 FakeGetPriority(const void*) { return g_eventPriority; }
void* g_eventVtable[8] = {};
void SetupEvent(Raw& event, int32 type, int32 priority) {
    std::memset(event.b, 0, sizeof(event.b));
    g_eventType = type;
    g_eventPriority = priority;
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeGetType);
    g_eventVtable[3] = reinterpret_cast<void*>(&FakeGetPriority);
    Put<void*>(event.b, 0, g_eventVtable);
}
} // namespace

int main() {
    Raw ped, vehicle, other, event, modelInfo, colModel;

    // Ctor: bools false, anim null, padding untouched.
    {
        Reset();
        alignas(8) char buf[sizeof(CTaskSimpleGetUp)];
        std::memset(buf, 0xA5, sizeof(buf));
        CTaskSimpleGetUp* task = ::new (buf) CTaskSimpleGetUp();
        assert(!task->m_bHasPedGotUp && !task->m_bIsFinished);
        assert(task->m_pAnim == nullptr);
        assert(task->GetTaskType() == 205);
        for (int i = 0x12; i < 0x18; ++i)
            assert(static_cast<uint8>(buf[i]) == 0xA5);
        task->~CTaskSimpleGetUp();
        assert(g_finishCb == 0);
    }

    // Clone copies nothing; dtor resets callback, keeps pointer.
    {
        Reset();
        CTaskSimpleGetUp task;
        void* anim = NewAnim();
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        task.m_bHasPedGotUp = task.m_bIsFinished = true;
        CTask* clone = task.Clone();
        CTaskSimpleGetUp* up =
            static_cast<CTaskSimpleGetUp*>(clone);
        assert(!up->m_bHasPedGotUp && !up->m_bIsFinished);
        assert(up->m_pAnim == nullptr);
        delete clone;
        task.~CTaskSimpleGetUp();
        assert(g_finishCb == 1);
        assert(g_lastFinishAnim == anim);
        assert(g_lastFinishData == nullptr);
        assert(task.m_pAnim != nullptr); // not nulled (quirk)
        task.m_pAnim = nullptr;
    }

    // FinishAnimGetUpCB uses data->m_pAnim, ignores anim arg.
    {
        Reset();
        CTaskSimpleGetUp task;
        void* anim = NewAnim();
        void* otherAnim = NewAnim();
        Put<float>(otherAnim, 0x34, 7.0f);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        CTaskSimpleGetUp::FinishAnimGetUpCB(
            static_cast<CAnimBlendAssociation*>(otherAnim), &task);
        assert(task.m_bIsFinished && task.m_bHasPedGotUp);
        assert(task.m_pAnim == nullptr);
        assert(Near(Get<float>(anim, 0x34), -1000.0f));
        assert(Near(Get<float>(otherAnim, 0x34), 7.0f));
    }

    // MakeAbortable: other priorities false; priority 2 kills
    // blend only; priority 1 without event.
    {
        Reset();
        SetupPed(ped);
        Put<uint64>(ped.b, 0x58C, kBit35 | kBit20);
        CTaskSimpleGetUp task;
        void* anim = NewAnim();
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 0, nullptr));
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 3, nullptr));
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 2, nullptr));
        assert(Near(Get<float>(anim, 0x34), -1000.0f));
        assert(task.m_pAnim != nullptr && g_finishCb == 0);
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit35));
        assert(Get<uint64>(ped.b, 0x58C) & kBit20);
        // Priority 1, no event, anim live: full abort.
        Put<uint64>(ped.b, 0x58C, kBit35);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        assert(g_finishCb == 1 && g_lastFinishData == nullptr);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bHasPedGotUp && task.m_bIsFinished);
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit35));
        // No anim: already-up decides.
        CTaskSimpleGetUp task2;
        assert(!task2.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        task2.m_bHasPedGotUp = true;
        Put<uint64>(ped.b, 0x58C, kBit35);
        assert(task2.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit35));
    }

    // MakeAbortable priority 1 with events.
    {
        Reset();
        SetupPed(ped);
        CTaskSimpleGetUp task;
        // Type 9, both bytes set: abort even without anim/up.
        SetupEvent(event, 9, 0);
        Put<uint8>(event.b, 0x48, 1);
        Put<uint8>(event.b, 0x0D, 1);
        Put<uint64>(ped.b, 0x58C, kBit35);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit35));
        // Type 9, byte missing, young event: check-only path,
        // anim kept even when already up (quirk).
        void* anim = NewAnim();
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        task.m_bHasPedGotUp = false;
        SetupEvent(event, 9, 0);
        Put<uint32>(event.b, 0x20, 6000);
        CTimer::m_snTimeInMilliseconds = 10000;
        CTimer::ms_fTimeStep = 50.0f; // window = 3000 < 4000
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        assert(task.m_pAnim != nullptr && g_finishCb == 0);
        task.m_bHasPedGotUp = true;
        Put<uint64>(ped.b, 0x58C, kBit35);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        assert(task.m_pAnim != nullptr && g_finishCb == 0);
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit35));
        // Old event (elapsed 100 <= window): full abort.
        task.m_bHasPedGotUp = false;
        Put<uint32>(event.b, 0x20, 9900);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        assert(task.m_pAnim == nullptr && g_finishCb == 1);
        assert(task.m_bHasPedGotUp && task.m_bIsFinished);
        // Non-9 event: priority gate at 61.
        CTaskSimpleGetUp task2;
        SetupEvent(event, 5, 60);
        assert(!task2.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        SetupEvent(event, 5, 61);
        task2.m_bHasPedGotUp = true;
        assert(task2.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
    }

    // ProcessPed: finished, progress gate, bit management.
    {
        Reset();
        SetupPed(ped);
        CTaskSimpleGetUp task;
        task.m_bIsFinished = true;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(Get<uint32>(ped.b, 0x698) & 0x8);
        // Anim at >= 75% of duration: bit35 cleared, bit20 off.
        task.m_bIsFinished = false;
        void* anim = NewAnim(4.0f, 3.0f);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        Put<uint64>(ped.b, 0x58C, kBit35);
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit35));
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit20));
        // Earlier: bit20 set.
        Put<float>(anim, 0x38, 2.9f);
        Put<uint64>(ped.b, 0x58C, kBit35);
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(!(Get<uint64>(ped.b, 0x58C) & kBit35));
        assert(Get<uint64>(ped.b, 0x58C) & kBit20);
        task.m_pAnim = nullptr;
    }

    // StartAnim anim path via ProcessPed (no vehicle): anim
    // 0x70 without a 0x800 association, 0x73 with one.
    {
        Reset();
        SetupPed(ped);
        Put<void*>(ped.b, 0x180, other.b);
        CTaskSimpleGetUp task;
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendCalls == 1 && g_blendGroup == 0);
        assert(g_blendId == 0x70);
        assert(Near(g_blendDelta, 1000.0f));
        assert(task.m_pAnim ==
               static_cast<CAnimBlendAssociation*>(g_blendResult));
        assert(g_finishCb == 1 && g_lastFinishData == &task);
        assert(g_setPedStateCalls == 1 && g_setPedStateArg == 1);
        assert(Get<void*>(ped.b, 0x180) == nullptr);
        task.m_pAnim = nullptr;

        Reset();
        SetupPed(ped);
        g_firstAssoc = NewAnim();
        CTaskSimpleGetUp task2;
        assert(task2.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendId == 0x73);
        task2.m_pAnim = nullptr;
    }

    // StartAnim blocked by vehicle, non-player: pad gate, then
    // full damage-event sequence.
    {
        Reset();
        SetupPed(ped);
        std::memset(vehicle.b, 0, sizeof(vehicle.b));
        g_vehicleResult = vehicle.b;
        std::memset(g_pad.b, 0, sizeof(g_pad.b));
        CTaskSimpleGetUp task;
        assert(!task.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(Get<uint64>(ped.b, 0x58C) & kBit35);
        assert(g_order.empty() && g_blendCalls == 0);
        // Pad active: damage 1000, affects -> compute response.
        Put<uint16>(g_pad.b, 0x110, 1);
        Put<uint64>(ped.b, 0x584, uint64(0x100)); // witnessed bit
        CTimer::m_snTimeInMilliseconds = 4242;
        assert(!task.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_order == "CEAPGec");
        assert(g_calcEntity == vehicle.b);
        assert(Near(g_calcDamage, 1000.0f));
        assert(g_calcWeapon == 50 && g_calcPiece == 3);
        assert(!g_calcArg);
        assert(g_eventInflictor == vehicle.b);
        assert(g_eventTime == 4242);
        assert(g_eventWeapon == 50 && g_eventPiece == 3);
        assert(g_eventHitDir == 0 && !g_eventJumped);
        assert(g_eventWitnessed);
        assert(g_computeResponse ==
               static_cast<char*>(g_eventPtr) + 0x40);
        assert(g_computeArg);
        assert(g_groupArg == g_holder.b + 0xC8);
        assert(!g_groupFlag);
        // Affects false: m_bDamageCalculated set, no compute.
        Reset();
        SetupPed(ped);
        g_vehicleResult = vehicle.b;
        Put<uint16>(g_pad.b, 0x110, 1);
        g_affects = false;
        CTaskSimpleGetUp task2;
        assert(!task2.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_order == "CEAGec");
        assert(g_groupEventByte4A == 1);
        assert(!g_eventWitnessed);
    }

    // Blocked, player: damage is the time step; zero blocks.
    {
        Reset();
        SetupPed(ped);
        g_vehicleResult = vehicle.b;
        g_isPlayer = true;
        CTimer::ms_fTimeStep = 2.5f;
        CTaskSimpleGetUp task;
        assert(!task.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(Near(g_calcDamage, 2.5f));
        Reset();
        SetupPed(ped);
        g_vehicleResult = vehicle.b;
        g_isPlayer = true;
        CTimer::ms_fTimeStep = 0.0f;
        CTaskSimpleGetUp task2;
        assert(!task2.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_order.empty());
        assert(Get<uint64>(ped.b, 0x58C) & kBit35);
        // ProcessPed with no anim after blocked StartAnim:
        // bit20 set, bit35 kept.
        assert(!task2.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(Get<uint64>(ped.b, 0x58C) & kBit35);
        assert(Get<uint64>(ped.b, 0x58C) & kBit20);
    }

    // Vehicle exemptions fall through to the anim path.
    {
        Reset();
        SetupPed(ped);
        std::memset(vehicle.b, 0, sizeof(vehicle.b));
        g_vehicleResult = vehicle.b;
        Put<int32>(vehicle.b, 0x734, 9);
        CTaskSimpleGetUp task;
        assert(task.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        task.m_pAnim = nullptr;
        Reset();
        SetupPed(ped);
        g_vehicleResult = vehicle.b;
        Put<int32>(vehicle.b, 0x734, 0);
        Put<void*>(ped.b, 0x150, vehicle.b);
        CTaskSimpleGetUp task2;
        assert(task2.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        task2.m_pAnim = nullptr;
    }

    // Blocking vehicle at ped+0x180: frame phase and collision
    // decide; inflictor stays the (null) clear-of-cars result.
    {
        auto setupOther = [&]() {
            Reset();
            SetupPed(ped);
            std::memset(other.b, 0, sizeof(other.b));
            Put<uint8>(other.b, 0x5A, 2);
            Put<void*>(other.b, 0x18, g_matrix.b);
            Put<int16>(other.b, 0x32, 9);
            Put<void*>(ped.b, 0x180, other.b);
            std::memset(modelInfo.b, 0, sizeof(modelInfo.b));
            Put<void*>(modelInfo.b, 0x30, colModel.b);
            modelInfoPtrs[7] = modelInfo.b;
            modelInfoPtrs[9] = modelInfo.b;
            Put<uint16>(g_pad.b, 0x110, 1);
        };
        // Phase != 0: blocked without collision test.
        setupOther();
        CTimer::m_FrameCounter = 0; // (0+0+5)&7 = 5
        CTaskSimpleGetUp task;
        assert(!task.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_colCalls == 0);
        assert(g_calcEntity == nullptr); // quirk
        assert(g_eventInflictor == nullptr);
        // Phase == 0, no collision: anim path.
        setupOther();
        CTimer::m_FrameCounter = 3; // (3+0+5)&7 = 0
        g_colResult = 0;
        CTaskSimpleGetUp task2;
        assert(task2.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_colCalls == 1);
        assert(g_colArgs[0] == g_matrix.b);
        assert(g_colArgs[1] == colModel.b);
        assert(g_colArgs[2] == g_matrix.b);
        assert(g_colArgs[3] == colModel.b);
        assert(g_colArgs[4] != nullptr);
        assert(g_colArgs[5] == nullptr && !g_colFlag);
        task2.m_pAnim = nullptr;
        // Phase == 0, collision: blocked; missing other matrix
        // is allocated and updated from other+8.
        setupOther();
        CTimer::m_FrameCounter = 3;
        g_colResult = 1;
        Put<void*>(other.b, 0x18, nullptr);
        CTaskSimpleGetUp task3;
        assert(!task3.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_allocMatrixCalls == 1);
        assert(g_updateMatrixCalls == 1);
        assert(g_updateTransform == other.b + 8);
        assert(g_updateMatrix == g_matrix.b);
        // Invalid other vehicle: anim path, no collision.
        setupOther();
        g_vehicleValid = false;
        CTaskSimpleGetUp task4;
        assert(task4.StartAnim(reinterpret_cast<CPed*>(ped.b)));
        assert(g_colCalls == 0);
        task4.m_pAnim = nullptr;
    }

    // Serialize: only the type, fence honoured.
    {
        Reset();
        CTaskSimpleGetUp task;
        useDataFence = 1;
        task.Serialize();
        useDataFence = 0;
        assert(g_fence == 1);
        assert(g_saved.size() == 4);
        int32 type = 0;
        std::memcpy(&type, g_saved.data(), 4);
        assert(type == 205);
        assert(g_serializeError[0] == 0);
    }

    std::printf("test_task_simple_get_up: all passed\n");
    return 0;
}
