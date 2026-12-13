// Host tests for CPedAttractorManager (reversed, NOT verified
// on device). Stubs for already-reversed symbols are weak and
// come first so real definitions win when linked; externals not
// yet reversed (CPedAttractor family, scripted effects, world
// LOS, task manager) get strong test doubles in this file only.
// No libc/std::/global new/delete/typeinfo stubs. The subclass
// vtable fixtures below stand in for the not-yet-reversed
// CPedAttractor subclasses that RegisterPed constructs by hand.
#include "../source/game/Peds/PedAttractorManager.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- weak stubs for already-reversed symbols ----
extern "C" __attribute__((weak)) void stub_Normalise(CVector* v)
    asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void stub_Normalise(CVector* v) {
    const float mag = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    } else {
        v->x = 1.0f;
    }
}
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v) {
    *out = CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz);
}
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}

extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*)
    asm("_ZN7CMatrixD1Ev");
extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*) {}

// ---- controllable test-double state ----
static int32 stub_scriptedIndex = -1;
static bool stub_effectActive = true;
static bool stub_losClear = true;
static int32 stub_wanderResult = 4;
static CTask* stub_taskByType[512] = {};
static int stub_ctorCalls = 0;
static int32 stub_ctorMax = 0;
static float stub_ctorParams[7] = {};
static int stub_registerCalls = 0;
static int stub_arrivalCalls = 0;
static int stub_departureCalls = 0;
static int stub_deleteCalls = 0;
static int stub_taskDeleteCalls = 0;

extern "C" int32 stub_GetIndex(const C2dEffect*)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
extern "C" int32 stub_GetIndex(const C2dEffect*) {
    return stub_scriptedIndex;
}
extern "C" bool stub_IsEffectActive(const CEntity*, const C2dEffect*)
    asm("_ZN15CEventAttractor14IsEffectActiveEPK7CEntityPK9C2dEffect");
extern "C" bool stub_IsEffectActive(const CEntity*, const C2dEffect*) {
    return stub_effectActive;
}
extern "C" bool stub_LosClear(const CVector&, const CVector&, bool, bool,
                              bool, bool, bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
extern "C" bool stub_LosClear(const CVector&, const CVector&, bool, bool,
                              bool, bool, bool, bool, bool) {
    return stub_losClear;
}
extern "C" int32 stub_WanderClear(const CVector&, const CVector&, float,
                                  int32)
    asm("_ZN20CPedGeometryAnalyser17IsWanderPathClearERK7CVectorS2_fi");
extern "C" int32 stub_WanderClear(const CVector&, const CVector&, float,
                                  int32) {
    return stub_wanderResult;
}
extern "C" CTask* stub_FindTask(const void*, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" CTask* stub_FindTask(const void*, int32 type) {
    return (type >= 0 && type < 512) ? stub_taskByType[type] : nullptr;
}

// ---- CPedAttractor test doubles ----
extern "C" void* stub_AttractorNew(std::size_t)
    asm("_ZN13CPedAttractornwEm");
extern "C" void* stub_AttractorNew(std::size_t) {
    return std::malloc(0xEC);
}
extern "C" void stub_AttractorCtor(CPedAttractor* self, C2dEffect* effect,
                                   CEntity* entity, int32 moveState,
                                   int32 maxNoOfPeds, float spacing,
                                   float achieve, float shuffle, float arrive,
                                   float heading, float deltaPos,
                                   float deltaHeading)
    asm("_ZN13CPedAttractorC2EP9C2dEffectP7CEntityiifffffff");
extern "C" void stub_AttractorCtor(CPedAttractor* self, C2dEffect* effect,
                                   CEntity* entity, int32 moveState,
                                   int32 maxNoOfPeds, float spacing,
                                   float achieve, float shuffle, float arrive,
                                   float heading, float deltaPos,
                                   float deltaHeading) {
    std::memset(static_cast<void*>(self), 0, sizeof(CPedAttractor));
    self->m_pEffect = effect;
    self->m_pEntity = entity;
    self->m_iMoveState = moveState;
    self->m_iMaxNoOfPeds = maxNoOfPeds;
    self->m_fSpacing = spacing;
    stub_ctorCalls++;
    stub_ctorMax = maxNoOfPeds;
    stub_ctorParams[0] = spacing;
    stub_ctorParams[1] = achieve;
    stub_ctorParams[2] = shuffle;
    stub_ctorParams[3] = arrive;
    stub_ctorParams[4] = heading;
    stub_ctorParams[5] = deltaPos;
    stub_ctorParams[6] = deltaHeading;
}
static void RemovePedFrom(SArray<CPed*>& array, CPed* ped) {
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (array.dataPtr[i] == ped) {
            std::memmove(&array.dataPtr[i], &array.dataPtr[i + 1],
                         (array.numEntries - 1 - i) * sizeof(CPed*));
            array.numEntries--;
            return;
        }
    }
}
extern "C" void stub_AttractorRegisterPed(CPedAttractor* self, CPed* ped)
    asm("_ZN13CPedAttractor11RegisterPedEP4CPed");
extern "C" void stub_AttractorRegisterPed(CPedAttractor* self, CPed* ped) {
    stub_registerCalls++;
    self->m_attractPeds.Add(ped);
}
extern "C" void stub_AttractorArrival(CPedAttractor* self, CPed* ped)
    asm("_ZN13CPedAttractor16BroadcastArrivalEP4CPed");
extern "C" void stub_AttractorArrival(CPedAttractor* self, CPed* ped) {
    stub_arrivalCalls++;
    RemovePedFrom(self->m_attractPeds, ped);
    self->m_arrivedPeds.Add(ped);
}

template <int32 N>
static int32 FakeGetType(const CPedAttractor*) {
    return N;
}
static void FakeD2(CPedAttractor*) {}
static void FakeD0(CPedAttractor* self) {
    stub_deleteCalls++;
    std::free(self->m_attractPeds.dataPtr);
    std::free(self->m_arrivedPeds.dataPtr);
    std::free(self->m_pedTaskPairs.dataPtr);
    std::free(self);
}
static bool FakeIsAtHead(const CPedAttractor*, CPed*) { return false; }
static void FakeComputePos(const CPedAttractor*, int32, CVector&) {}
static void FakeComputeHeading(const CPedAttractor*, int32, float&) {}
static void FakeDeparture(CPedAttractor* self, CPed* ped) {
    stub_departureCalls++;
    RemovePedFrom(self->m_arrivedPeds, ped);
    RemovePedFrom(self->m_attractPeds, ped);
}

#define FAKE_VTABLE(name, type)                                         \
    extern "C" void* name[9] asm(#name);                                \
    void* name[9] = {                                        \
        nullptr, nullptr,                                               \
        reinterpret_cast<void*>(&FakeGetType<type>),                    \
        reinterpret_cast<void*>(&FakeD2),                               \
        reinterpret_cast<void*>(&FakeD0),                               \
        reinterpret_cast<void*>(&FakeIsAtHead),                         \
        reinterpret_cast<void*>(&FakeComputePos),                       \
        reinterpret_cast<void*>(&FakeComputeHeading),                   \
        reinterpret_cast<void*>(&FakeDeparture),                        \
    }
FAKE_VTABLE(_ZTV16CPedAtmAttractor, 0);
FAKE_VTABLE(_ZTV17CPedSeatAttractor, 1);
FAKE_VTABLE(_ZTV17CPedStopAttractor, 2);
FAKE_VTABLE(_ZTV18CPedPizzaAttractor, 3);
FAKE_VTABLE(_ZTV20CPedShelterAttractor, 4);
FAKE_VTABLE(_ZTV26CPedTriggerScriptAttractor, 5);
FAKE_VTABLE(_ZTV19CPedLookAtAttractor, 6);
FAKE_VTABLE(_ZTV21CPedScriptedAttractor, 7);
FAKE_VTABLE(_ZTV17CPedParkAttractor, 8);
FAKE_VTABLE(_ZTV17CPedStepAttractor, 9);

static void* FakeVTables[10] = {
    _ZTV16CPedAtmAttractor, _ZTV17CPedSeatAttractor,
    _ZTV17CPedStopAttractor, _ZTV18CPedPizzaAttractor,
    _ZTV20CPedShelterAttractor, _ZTV26CPedTriggerScriptAttractor,
    _ZTV19CPedLookAtAttractor, _ZTV21CPedScriptedAttractor,
    _ZTV17CPedParkAttractor, _ZTV17CPedStepAttractor,
};

// Pool global for RestoreStuffFromMem.
struct FakePool {
    CPedAttractor* objects;
    int8* flags;
    int32 size;
    int32 firstFree;
};
static FakePool fakePool = {nullptr, nullptr, 0, 0};
extern "C" FakePool* stub_pool asm("_ZN6CPools20ms_pPedAttractorPoolE");
FakePool* stub_pool = &fakePool;

// ---- fixtures ----
static CPedAttractor* MakeAttractor(int32 type, C2dEffect* effect,
                                    CEntity* entity, int32 maxPeds = 5) {
    CPedAttractor* a =
        static_cast<CPedAttractor*>(std::malloc(0xEC));
    stub_AttractorCtor(a, effect, entity, 0, maxPeds, 1.0f, 30000.0f,
                       3000.0f, 0.2f, 0.1f, 0.1f, 0.1f);
    *reinterpret_cast<void**>(a) =
        static_cast<char*>(FakeVTables[type]) + 0x10;
    return a;
}

static std::vector<char> MakePedStorage(const CVector& pos) {
    std::vector<char> storage(0x600, 0);
    *reinterpret_cast<CVector*>(storage.data() + 0x8) = pos;
    // intelligence block; task manager is at +8 inside it.
    static char intelligence[0x40] = {};
    *reinterpret_cast<char**>(storage.data() + 0x538) = intelligence;
    return storage;
}

static C2dEffect MakeEffect(uint8 subtype) {
    C2dEffect effect{};
    effect.m_posn = CVector(1.0f, 2.0f, 3.0f);
    effect.m_type = 3;
    effect.attr.q.m_queueDir = CVector(1.0f, 0.0f, 0.0f);
    effect.attr.q.m_useDir = CVector(0.0f, 1.0f, 0.0f);
    effect.attr.q.m_forwardDir = CVector(0.0f, 0.0f, 1.0f);
    effect.attr.q.m_type = subtype;
    return effect;
}

int main() {
    // SArray growth: 0 -> 4 -> 9.
    {
        SArray<int32> array;
        for (int32 i = 0; i < 4; i++) array.Add(i);
        CHECK(array.numAlloced == 4 && array.numEntries == 4);
        array.Add(4);
        CHECK(array.numAlloced == 9 && array.dataPtr[4] == 4);
        std::free(array.dataPtr);
    }

    // ComputeEffect* with a translated identity matrix.
    {
        CMatrix matrix;
        matrix.xx = matrix.yy = matrix.zz = 1.0f;
        matrix.tx = 10.0f;
        matrix.ty = 20.0f;
        matrix.tz = 30.0f;
        C2dEffect effect = MakeEffect(1);
        CVector out;
        CPedAttractorManager::ComputeEffectPos(&effect, matrix, out);
        CHECK_F(out.x, 11.0f);
        CHECK_F(out.y, 22.0f);
        CHECK_F(out.z, 33.0f);
        CPedAttractorManager::ComputeEffectQueueDir(&effect, matrix, out);
        CHECK_F(out.x, 1.0f);
        CHECK_F(out.y, 0.0f);
        CPedAttractorManager::ComputeEffectUseDir(&effect, matrix, out);
        CHECK_F(out.y, 1.0f);
        CPedAttractorManager::ComputeEffectForwardDir(&effect, matrix, out);
        CHECK_F(out.z, 1.0f);
    }

    auto pedStorage = MakePedStorage(CVector(0, 0, 0));
    CPed* ped = reinterpret_cast<CPed*>(pedStorage.data());
    auto ped2Storage = MakePedStorage(CVector(5, 0, 0));
    CPed* ped2 = reinterpret_cast<CPed*>(ped2Storage.data());
    CEntity* entity = reinterpret_cast<CEntity*>(0x1000);
    CEntity* entity2 = reinterpret_cast<CEntity*>(0x2000);

    // RegisterPedWithAttractor: guards + creation + reuse.
    {
        CPedAttractorManager mgr{};
        C2dEffect effect = MakeEffect(0); // atm
        stub_scriptedIndex = -1;
        stub_effectActive = false;
        CHECK(mgr.RegisterPedWithAttractor(ped, &effect, entity, 0) ==
              nullptr);
        stub_effectActive = true;
        stub_ctorCalls = 0;
        CPedAttractor* a =
            mgr.RegisterPedWithAttractor(ped, &effect, entity, 7);
        CHECK(a != nullptr);
        CHECK(stub_ctorCalls == 1 && stub_ctorMax == 5);
        CHECK_F(stub_ctorParams[3], 0.2f);   // arriveRange
        CHECK_F(stub_ctorParams[4], 0.15f);  // headingRange (atm)
        CHECK(a->GetType() == 0);
        CHECK(mgr.m_atms.numEntries == 1);
        CHECK(a->m_iMoveState == 7);
        CHECK(mgr.IsPedRegisteredWithEffect(ped));
        CHECK(mgr.IsPedRegisteredWithEffect(ped, &effect, entity));
        CHECK(!mgr.IsPedRegisteredWithEffect(ped, &effect, entity2));
        // Already registered -> nullptr.
        CHECK(mgr.RegisterPedWithAttractor(ped, &effect, entity, 0) ==
              nullptr);
        // Second ped reuses the same attractor.
        CHECK(mgr.RegisterPedWithAttractor(ped2, &effect, entity, 0) == a);
        CHECK(stub_ctorCalls == 1);
        CHECK(a->m_attractPeds.numEntries == 2);
        // Wrong effect type / subtype.
        C2dEffect bad = MakeEffect(1);
        bad.m_type = 2;
        CHECK(mgr.RegisterPedWithAttractor(ped, &bad, entity, 0) == nullptr);
        C2dEffect badSub = MakeEffect(10);
        CHECK(mgr.RegisterPedWithAttractor(ped, &badSub, entity, 0) ==
              nullptr);
        // Shelter params.
        C2dEffect shelter = MakeEffect(4);
        CPedAttractor* s =
            mgr.RegisterPedWithAttractor(ped, &shelter, entity, 0);
        CHECK(s != nullptr && s->GetType() == 4);
        CHECK_F(stub_ctorParams[3], 0.5f);
        CHECK_F(stub_ctorParams[4], 6.28f);
        CHECK(mgr.m_shelters.numEntries == 1);
    }

    // HasEmptySlot / GetPedUsingEffect / HasQueueTailArrivedAtSlot.
    {
        CPedAttractorManager mgr{};
        C2dEffect effect = MakeEffect(1); // seat, max 1
        CPedAttractor* a = MakeAttractor(1, &effect, entity, 1);
        mgr.m_seats.Add(a);
        CHECK(mgr.HasEmptySlot(&effect, entity));
        CHECK(mgr.GetPedUsingEffect(&effect, entity) == nullptr);
        CHECK(mgr.HasQueueTailArrivedAtSlot(&effect, entity));
        a->m_attractPeds.Add(ped);
        CHECK(!mgr.HasEmptySlot(&effect, entity));
        // Arrived queue drives GetPedUsingEffect + tail checks.
        RemovePedFrom(a->m_attractPeds, ped);
        a->m_arrivedPeds.Add(ped);
        CHECK(mgr.GetPedUsingEffect(&effect, entity) == ped);
        stub_taskByType[0xEB] = nullptr;
        CHECK(!mgr.HasQueueTailArrivedAtSlot(&effect, entity));
        alignas(16) static char taskStorage[0x40];
        CTask* task = reinterpret_cast<CTask*>(taskStorage);
        stub_taskByType[0xEB] = task;
        CHECK(mgr.HasQueueTailArrivedAtSlot(&effect, entity));
        // Two arrived: tail slot must match task+0x20.
        a->m_arrivedPeds.Add(ped2);
        stub_taskByType[0xEA] = nullptr;
        CHECK(!mgr.HasQueueTailArrivedAtSlot(&effect, entity));
        *reinterpret_cast<int32*>(taskStorage + 0x20) = 1;
        stub_taskByType[0xEA] = task;
        CHECK(mgr.HasQueueTailArrivedAtSlot(&effect, entity));
        *reinterpret_cast<int32*>(taskStorage + 0x20) = 0;
        CHECK(!mgr.HasQueueTailArrivedAtSlot(&effect, entity));
        // Guards and quirks.
        CHECK(!mgr.HasEmptySlot(nullptr, entity));
        C2dEffect badSub = MakeEffect(10);
        CHECK(mgr.HasEmptySlot(&badSub, entity)); // quirk: true
        CHECK(mgr.HasQueueTailArrivedAtSlot(&badSub, entity));
        CHECK(mgr.GetPedUsingEffect(&badSub, entity) == nullptr);
        // Park/step swap in GetPedUsingEffect.
        C2dEffect park = MakeEffect(8);
        CPedAttractor* stepAttr = MakeAttractor(9, &park, entity);
        stepAttr->m_arrivedPeds.Add(ped2);
        mgr.m_steps.Add(stepAttr);
        CHECK(mgr.GetPedUsingEffect(&park, entity) == ped2);
    }

    // BroadcastArrival / BroadcastDeparture / DeRegisterPed.
    {
        CPedAttractorManager mgr{};
        C2dEffect effect = MakeEffect(2); // stop
        CPedAttractor* a = MakeAttractor(2, &effect, entity);
        mgr.m_stops.Add(a);
        a->m_attractPeds.Add(ped);
        CHECK(!mgr.BroadcastArrival(ped, nullptr));
        stub_arrivalCalls = 0;
        CHECK(mgr.BroadcastArrival(ped, a));
        CHECK(stub_arrivalCalls == 1);
        CHECK(a->m_arrivedPeds.numEntries == 1);
        // Departure empties queues -> removed + deleted.
        stub_deleteCalls = 0;
        CHECK(mgr.BroadcastDeparture(ped, a));
        CHECK(mgr.m_stops.numEntries == 0);
        CHECK(stub_deleteCalls == 1);
        // Unregistered ped cannot broadcast.
        CPedAttractor* b = MakeAttractor(2, &effect, entity);
        mgr.m_stops.Add(b);
        CHECK(!mgr.BroadcastDeparture(ped, b));
        CHECK(!mgr.DeRegisterPed(ped, b));
        // DeRegister from attract queue + task pair (task kept).
        b->m_attractPeds.Add(ped);
        b->m_attractPeds.Add(ped2);
        CPedTaskPair pair{};
        pair.m_pPed = ped;
        pair.m_pTask = reinterpret_cast<CTask*>(0x3000);
        b->m_pedTaskPairs.Add(pair);
        stub_departureCalls = 0;
        CHECK(mgr.DeRegisterPed(ped, b));
        CHECK(stub_departureCalls == 0); // was in attract queue
        CHECK(b->m_pedTaskPairs.numEntries == 0);
        CHECK(b->m_attractPeds.numEntries == 1);
        // DeRegister arrived ped -> BroadcastDeparture path, then
        // empty attractor deleted.
        RemovePedFrom(b->m_attractPeds, ped2);
        b->m_arrivedPeds.Add(ped2);
        stub_deleteCalls = 0;
        CHECK(mgr.DeRegisterPed(ped2, b));
        CHECK(stub_departureCalls == 1);
        CHECK(mgr.m_stops.numEntries == 0);
        CHECK(stub_deleteCalls == 1);
    }

    // RemoveEffect: flushes pairs, always false.
    {
        CPedAttractorManager mgr{};
        C2dEffect effect = MakeEffect(3); // pizza
        CPedAttractor* a = MakeAttractor(3, &effect, entity);
        mgr.m_pizzas.Add(a);
        alignas(16) static char taskStorage[0x40];
        static void* taskVTable[2];
        taskVTable[0] = nullptr;
        taskVTable[1] = reinterpret_cast<void*>(
            +[](CTask* t) {
                stub_taskDeleteCalls++;
                (void)t;
            });
        *reinterpret_cast<void**>(taskStorage) = taskVTable;
        CPedTaskPair pair{};
        pair.m_pPed = ped;
        pair.m_pTask = reinterpret_cast<CTask*>(taskStorage);
        pair.m_iSlot = 2;
        a->m_pedTaskPairs.Add(pair);
        stub_taskDeleteCalls = 0;
        CHECK(!mgr.RemoveEffect(&effect)); // quirk: always false
        CHECK(stub_taskDeleteCalls == 1);
        CHECK(a->m_pedTaskPairs.dataPtr[0].m_pPed == nullptr);
        CHECK(a->m_pedTaskPairs.dataPtr[0].m_pTask == nullptr);
        CHECK(a->m_pedTaskPairs.dataPtr[0].m_iSlot == -1);
    }

    // GetRelevantAttractor: subtype order, atms before seats.
    {
        CPedAttractorManager mgr{};
        C2dEffect effect = MakeEffect(1);
        CPedAttractor* seat = MakeAttractor(1, &effect, entity);
        CPedAttractor* atm = MakeAttractor(0, &effect, entity);
        seat->m_attractPeds.Add(ped);
        atm->m_arrivedPeds.Add(ped);
        mgr.m_seats.Add(seat);
        mgr.m_atms.Add(atm);
        CHECK(mgr.GetRelevantAttractor(ped, &effect, entity) == atm);
        CHECK(mgr.GetRelevantAttractor(ped2, &effect, entity) == nullptr);
    }

    // RestoreStuffFromMem: back-to-front pool scan, free skipped.
    {
        CPedAttractorManager mgr{};
        mgr.m_seats.Add(reinterpret_cast<CPedAttractor*>(0x9999));
        static char poolStorage[3 * 0xEC];
        static int8 poolFlags[3] = {0, -1, 0}; // middle free
        fakePool.objects = reinterpret_cast<CPedAttractor*>(poolStorage);
        fakePool.flags = poolFlags;
        fakePool.size = 3;
        C2dEffect effect = MakeEffect(1);
        CPedAttractor* seat = reinterpret_cast<CPedAttractor*>(poolStorage);
        stub_AttractorCtor(seat, &effect, entity, 0, 1, 1, 0, 0, 0, 0, 0, 0);
        *reinterpret_cast<void**>(seat) =
            static_cast<char*>(FakeVTables[1]) + 0x10;
        CPedAttractor* atm =
            reinterpret_cast<CPedAttractor*>(poolStorage + 2 * 0xEC);
        stub_AttractorCtor(atm, &effect, entity, 0, 5, 1, 0, 0, 0, 0, 0, 0);
        *reinterpret_cast<void**>(atm) =
            static_cast<char*>(FakeVTables[0]) + 0x10;
        mgr.RestoreStuffFromMem();
        CHECK(mgr.m_seats.numEntries == 1);
        CHECK(mgr.m_seats.dataPtr[0] == seat);
        CHECK(mgr.m_atms.numEntries == 1);
        CHECK(mgr.m_atms.dataPtr[0] == atm);
        fakePool.size = 0;
    }

    // IsApproachable: shelter LOS, forward-dot gates, wander path.
    {
        CMatrix matrix;
        matrix.xx = matrix.yy = matrix.zz = 1.0f;
        C2dEffect shelter = MakeEffect(4);
        shelter.m_posn = CVector(0, 0, 0);
        stub_losClear = true;
        CHECK(CPedAttractorManager::IsApproachable(&shelter, matrix, 0, ped));
        stub_losClear = false;
        CHECK(!CPedAttractorManager::IsApproachable(&shelter, matrix, 0, ped));
        // Non-shelter: forward +Y, ped at origin, effect at origin
        // -> pedDot - posDot == 0 -> false.
        C2dEffect seat = MakeEffect(1);
        seat.m_posn = CVector(0, 0, 0);
        seat.attr.q.m_forwardDir = CVector(0, 1, 0);
        CHECK(!CPedAttractorManager::IsApproachable(&seat, matrix, 0, ped));
        // Ped in front (+Y) and aligned: wander result decides.
        auto frontStorage = MakePedStorage(CVector(0, 5, 0));
        CPed* frontPed = reinterpret_cast<CPed*>(frontStorage.data());
        stub_wanderResult = 4;
        CHECK(CPedAttractorManager::IsApproachable(&seat, matrix, 0,
                                                   frontPed));
        stub_wanderResult = 3;
        CHECK(!CPedAttractorManager::IsApproachable(&seat, matrix, 0,
                                                    frontPed));
        // Ped in front but sideways: dot with dir <= 0.25 -> false.
        auto sideStorage = MakePedStorage(CVector(10, 1, 0));
        CPed* sidePed = reinterpret_cast<CPed*>(sideStorage.data());
        stub_wanderResult = 4;
        CHECK(!CPedAttractorManager::IsApproachable(&seat, matrix, 0,
                                                    sidePed));
    }

    if (failures == 0) {
        std::printf("test_ped_attractor_manager: all checks passed\n");
        return 0;
    }
    std::printf("test_ped_attractor_manager: %d failures\n", failures);
    return 1;
}
