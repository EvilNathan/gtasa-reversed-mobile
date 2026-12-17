// Differential A/B wave 6: Tasks destructor family (D0/D1/D2).
//
// Why this group: at HEAD 9e567a8 the ledger has 11,533 symbols
// with no DT_TEST coverage; Tasks is the largest uncovered
// subsystem (2,661), but most of it (ProcessPed / ControlSubTask /
// Create{First,Next}SubTask / Clone / Serialize) needs a live
// CPed/CVehicle/anim/save state. The destructor family is its
// largest isolated slice: 699 uncovered D0/D1/D2 symbols.
// Auditing every dtor body in source/game/Task/*.cpp shows they
// are defaulted/empty or gated on a null/zero field
// (CleanUpOldReference on a null entity, SetFinish/DeleteCallback
// on a null anim association, RemoveAnimBlockRef on a zero
// referenced flag, delete of a null subtask/utility/route), so a
// zeroed object runs them isolated on both sides. This file
// calls 684 of the 699.
//
// Strategy (same fake-pool pattern as test_tasks.cpp runDtor,
// generalised to the whole family; layouts: CTask vptr +0x00,
// m_pParent +0x08, CTaskComplex m_pSubTask +0x10, task pool
// stride 0xA8, allocator pool stride 0x30):
//  - D1/D2 on a pattern buffer with the object area zeroed;
//    D0 on an object inside the fake task/allocator pool (both
//    pools installed per side), so the deleting destructor's
//    pool free (flag byte + freeIndex) is compared too. D0 slot
//    index and pool freeIndex vary per iteration.
//  - Variants: plain zeroed, m_pParent = shared sentinel, and
//    for CTaskComplex-derived classes m_pSubTask = recording
//    fake task (vtable slot 1 = deleting dtor), so the base
//    CTaskComplex subtask delete is exercised and recorded.
//    Object/storage bytes compared excluding the vtable lane
//    (different libraries); guard/pattern bytes included.
//  - CTaskComplexUseSequence gets m_id = -1 preset at +0x18
//    (its dtor releases the sequence for any other id).
//  - Cases split to <=8 symbols so one crash blocks <=8.
//
// Honest scope: zeroed objects exercise the empty-state paths
// only. Non-null entity/anim/utility cleanup paths are NOT
// exercised here (per-class pointer offsets are not curated in
// this file; test_tasks.cpp covers those for its leaf subset).
//
// NOT covered here (15 symbols, stay `reversed`):
//  - 9 abstract-class D0s of size 4 (CTask, CTaskSimple,
//    CTaskComplex, CTaskSimpleAnim, CTaskComplexEnterCar,
//    CTaskSimpleGoTo, CTaskComplexWander, CTaskComplexPartner,
//    CTaskAllocator): pure-virtual trap bodies, crash by design.
//  - CTaskComplexPlayHandSignalAnim D0/D1/D2: dtor else-if reads
//    the ms_modelInfoPtrs global array (state differs per lib).
//  - CTaskComplexProstituteSolicit D0/D1/D2: dtor calls
//    FindPlayerPed(-1) unconditionally (live player state).
#include "../framework.h"

namespace {

struct Buf { alignas(16) unsigned char b[0x400]; };
void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}
template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}

// Recording fake subtask: vtable slots record (slot, this).
struct Rec { int n = 0; int slot[8] = {}; void* self[8] = {}; };
Rec g_rec;
template <int N> void fakeSlot(void* self) {
    if (g_rec.n < 8) {
        g_rec.slot[g_rec.n] = N;
        g_rec.self[g_rec.n] = self;
    }
    ++g_rec.n;
}
void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&fakeSlot<0>),
    reinterpret_cast<void*>(&fakeSlot<1>),
    reinterpret_cast<void*>(&fakeSlot<2>),
    reinterpret_cast<void*>(&fakeSlot<3>),
    reinterpret_cast<void*>(&fakeSlot<4>),
    reinterpret_cast<void*>(&fakeSlot<5>),
    reinterpret_cast<void*>(&fakeSlot<6>),
    reinterpret_cast<void*>(&fakeSlot<7>),
    reinterpret_cast<void*>(&fakeSlot<8>),
    reinterpret_cast<void*>(&fakeSlot<9>),
    reinterpret_cast<void*>(&fakeSlot<10>),
    reinterpret_cast<void*>(&fakeSlot<11>),
    reinterpret_cast<void*>(&fakeSlot<12>),
    reinterpret_cast<void*>(&fakeSlot<13>),
    reinterpret_cast<void*>(&fakeSlot<14>),
    reinterpret_cast<void*>(&fakeSlot<15>),
};
alignas(16) unsigned char g_sub[0x40];
alignas(16) unsigned char g_parent[0x40];
void resetFakes() {
    fillPat(g_sub, sizeof g_sub, 0x51);
    put<void*>(g_sub, 0, g_fakeVtable);
    fillPat(g_parent, sizeof g_parent, 0x77);
    g_rec = Rec{};
}

// Fake CPool (storage +0x00, flags +0x08, size +0x10,
// freeIndex +0x14), same layout as test_tasks.cpp.
struct Pool {
    void* storage;
    unsigned char* flags;
    int size;
    int freeIndex;
    unsigned char owns;
    unsigned char deal;
    unsigned char pad[6];
};
static_assert(sizeof(Pool) == 0x20, "pool layout");
struct FakePool {
    static constexpr int kSlots = 16;
    alignas(16) unsigned char storage[kSlots * 0xA8];
    unsigned char flags[64];
    Pool pool{};
    void** globalSlot = nullptr;
    void* saved = nullptr;
    int stride = 0;
    void reset(int stride_, int freeIndex, unsigned seed) {
        stride = stride_;
        fillPat(storage, sizeof storage, seed);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<unsigned char>(0x80 | (i * 11 & 0x7F));
        pool.storage = storage;
        pool.flags = flags;
        pool.size = kSlots;
        pool.freeIndex = freeIndex;
        pool.owns = 0x5A;
        pool.deal = 0xA5;
        std::memset(pool.pad, 0x3C, sizeof pool.pad);
    }
    bool install(dt::Ctx& c, const char* globalMangled, bool origSide) {
        globalSlot = origSide ? c.orig<void**>(globalMangled)
                              : c.rev<void**>(globalMangled);
        if (!globalSlot) {
            c.check(false, globalMangled);
            return false;
        }
        saved = *globalSlot;
        *globalSlot = &pool;
        return true;
    }
    void restore() {
        if (globalSlot) *globalSlot = saved;
        globalSlot = nullptr;
    }
};
struct Pools {
    FakePool taskO, taskR, allocO, allocR;
    bool install(dt::Ctx& c) {
        return taskO.install(c, "_ZN6CPools12ms_pTaskPoolE", true) &&
               taskR.install(c, "_ZN6CPools12ms_pTaskPoolE", false) &&
               allocO.install(c, "_ZN6CPools21ms_pTaskAllocatorPoolE", true) &&
               allocR.install(c, "_ZN6CPools21ms_pTaskAllocatorPoolE", false);
    }
    void restore() {
        taskO.restore(); taskR.restore();
        allocO.restore(); allocR.restore();
    }
};

struct Entry {
    const char* sym;
    int kind;    // 0 = D0 (deleting, in pool), 1 = D1/D2
    int pool;    // 0 = task pool, 1 = allocator pool (D0 only)
    int complex; // CTaskComplex-derived: fake subtask variant
    int preset;  // 1 = m_id -1 at +0x18 (UseSequence)
    // r6 crash fix: +0x08 is m_pParent ONLY for CTask-derived
    // classes. CTaskAllocator base is 0x8, so +0x08 is the
    // first derived field (e.g. Attack m_pTarget, cleaned up
    // by its dtor); CTaskManager is not a CTask at all and
    // its dtor deletes task pointers from +0x00 on. Writing
    // the pattern sentinel there made both delete garbage.
    int noParent = 0;
};
void setupObj(unsigned char* obj, const Entry& e, int iter) {
    if (e.preset) put<int>(obj, 0x18, -1);
    if ((iter & 1) && !e.noParent)
        put<void*>(obj, 0x08, g_parent);       // m_pParent
    if ((iter & 2) && e.complex) put<void*>(obj, 0x10, g_sub);
}
void expectMaskedVptr(dt::Ctx& c, const unsigned char* o,
                      const unsigned char* r, size_t n, size_t vptrOff,
                      const char* what) {
    static unsigned char ob[16 * 0xA8], rb[16 * 0xA8];
    std::memcpy(ob, o, n);
    std::memcpy(rb, r, n);
    std::memset(ob + vptrOff, 0, 8);
    std::memset(rb + vptrOff, 0, 8);
    c.expectMem(ob, rb, n, what);
}
void runEntry(dt::Ctx& c, const Entry& e, Pools& pools) {
    using Fn = void (*)(void*);
    Fn o, r;
    if (!c.pair(e.sym, o, r)) return;
    for (int iter = 0; iter < 4; ++iter) {
        Rec recs[2];
        unsigned char subSnap[2][0x40], parentSnap[2][0x40];
        if (e.kind == 0) { // D0 inside the fake pool
            FakePool* fp[2] = {e.pool ? &pools.allocO : &pools.taskO,
                                e.pool ? &pools.allocR : &pools.taskR};
            const int stride = e.pool ? 0x30 : 0xA8;
            const int slot = 2 + iter;
            unsigned char* obj[2];
            for (int side = 0; side < 2; ++side) {
                fp[side]->reset(stride, (iter * 3) % 8, 0x44);
                obj[side] = fp[side]->storage + slot * stride;
                std::memset(obj[side], 0, stride);
                resetFakes();
                setupObj(obj[side], e, iter);
                if (side == 0) o(obj[side]); else r(obj[side]);
                recs[side] = g_rec;
                std::memcpy(subSnap[side], g_sub, 0x40);
                std::memcpy(parentSnap[side], g_parent, 0x40);
            }
            expectMaskedVptr(c, fp[0]->storage, fp[1]->storage,
                             FakePool::kSlots * stride,
                             slot * stride, e.sym);
            c.expectMem(fp[0]->flags, fp[1]->flags, 64, e.sym);
            c.expectEq<int>(fp[0]->pool.freeIndex,
                            fp[1]->pool.freeIndex, e.sym);
        } else { // D1/D2 on a stack buffer
            Buf bufs[2];
            for (int side = 0; side < 2; ++side) {
                fillPat(bufs[side].b, 0x400, 0x70 + iter);
                std::memset(bufs[side].b, 0, 0x200);
                resetFakes();
                setupObj(bufs[side].b, e, iter);
                if (side == 0) o(bufs[side].b); else r(bufs[side].b);
                recs[side] = g_rec;
                std::memcpy(subSnap[side], g_sub, 0x40);
                std::memcpy(parentSnap[side], g_parent, 0x40);
            }
            expectMaskedVptr(c, bufs[0].b, bufs[1].b, 0x400, 0, e.sym);
        }
        c.expectEq<int>(recs[0].n, recs[1].n, e.sym);
        for (int i = 0; i < 8; ++i) {
            c.expectEq<int>(recs[0].slot[i], recs[1].slot[i], e.sym);
            c.check(recs[0].self[i] == recs[1].self[i], e.sym);
        }
        c.expectMem(subSnap[0], subSnap[1], 0x40, e.sym);
        c.expectMem(parentSnap[0], parentSnap[1], 0x40, e.sym);
    }
}

const Entry kEntries[] = {
    {"_ZN20CTaskAllocatorAttackD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorAttack D0
    {"_ZN20CTaskAllocatorAttackD1Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorAttack D1
    {"_ZN20CTaskAllocatorAttackD2Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorAttack D2
    {"_ZN24CTaskAllocatorKillOnFootD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorKillOnFoot D0
    {"_ZN24CTaskAllocatorKillOnFootD1Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorKillOnFoot D1
    {"_ZN24CTaskAllocatorKillOnFootD2Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorKillOnFoot D2
    {"_ZN30CTaskAllocatorKillThreatsBasicD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorKillThreatsBasic D0
    {"_ZN30CTaskAllocatorKillThreatsBasicD1Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorKillThreatsBasic D1
    {"_ZN30CTaskAllocatorKillThreatsBasicD2Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorKillThreatsBasic D2
    {"_ZN41CTaskAllocatorKillThreatsBasicRandomGroupD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorKillThreatsBasicRandomGroup D0
    {"_ZN32CTaskAllocatorKillThreatsDrivebyD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorKillThreatsDriveby D0
    {"_ZN32CTaskAllocatorKillThreatsDrivebyD1Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorKillThreatsDriveby D1
    {"_ZN32CTaskAllocatorKillThreatsDrivebyD2Ev", 1, 1, 0, 0, 1}, // CTaskAllocatorKillThreatsDriveby D2
    {"_ZN33CTaskAllocatorPlayerCommandAttackD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorPlayerCommandAttack D0
    {"_ZN34CTaskAllocatorPlayerCommandRetreatD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorPlayerCommandRetreat D0
    {"_ZN21CTaskAllocatorRetreatD0Ev", 0, 1, 0, 0, 1}, // CTaskAllocatorRetreat D0
    {"_ZN21CTaskComplexArrestPedD0Ev", 0, 0, 1, 0}, // CTaskComplexArrestPed D0
    {"_ZN21CTaskComplexArrestPedD1Ev", 1, 0, 1, 0}, // CTaskComplexArrestPed D1
    {"_ZN21CTaskComplexArrestPedD2Ev", 1, 0, 1, 0}, // CTaskComplexArrestPed D2
    {"_ZN32CTaskComplexAttractorPartnerWaitD0Ev", 0, 0, 1, 0}, // CTaskComplexAttractorPartnerWait D0
    {"_ZN32CTaskComplexAttractorPartnerWaitD1Ev", 1, 0, 1, 0}, // CTaskComplexAttractorPartnerWait D1
    {"_ZN32CTaskComplexAttractorPartnerWaitD2Ev", 1, 0, 1, 0}, // CTaskComplexAttractorPartnerWait D2
    {"_ZN23CTaskComplexAvoidEntityD0Ev", 0, 0, 1, 0}, // CTaskComplexAvoidEntity D0
    {"_ZN23CTaskComplexAvoidEntityD1Ev", 1, 0, 1, 0}, // CTaskComplexAvoidEntity D1
    {"_ZN23CTaskComplexAvoidEntityD2Ev", 1, 0, 1, 0}, // CTaskComplexAvoidEntity D2
    {"_ZN39CTaskComplexAvoidOtherPedWhileWanderingD0Ev", 0, 0, 1, 0}, // CTaskComplexAvoidOtherPedWhileWandering D0
    {"_ZN39CTaskComplexAvoidOtherPedWhileWanderingD1Ev", 1, 0, 1, 0}, // CTaskComplexAvoidOtherPedWhileWandering D1
    {"_ZN39CTaskComplexAvoidOtherPedWhileWanderingD2Ev", 1, 0, 1, 0}, // CTaskComplexAvoidOtherPedWhileWandering D2
    {"_ZN17CTaskComplexBeCopD0Ev", 0, 0, 1, 0}, // CTaskComplexBeCop D0
    {"_ZN19CTaskComplexBeStillD0Ev", 0, 0, 1, 0}, // CTaskComplexBeStill D0
    {"_ZN20CTaskComplexCarDriveD0Ev", 0, 0, 1, 0}, // CTaskComplexCarDrive D0
    {"_ZN20CTaskComplexCarDriveD1Ev", 1, 0, 1, 0}, // CTaskComplexCarDrive D1
    {"_ZN20CTaskComplexCarDriveD2Ev", 1, 0, 1, 0}, // CTaskComplexCarDrive D2
    {"_ZN27CTaskComplexCarDriveMissionD0Ev", 0, 0, 1, 0}, // CTaskComplexCarDriveMission D0
    {"_ZN27CTaskComplexCarDriveMissionD1Ev", 1, 0, 1, 0}, // CTaskComplexCarDriveMission D1
    {"_ZN27CTaskComplexCarDriveMissionD2Ev", 1, 0, 1, 0}, // CTaskComplexCarDriveMission D2
    {"_ZN36CTaskComplexCarDriveMissionFleeSceneD0Ev", 0, 0, 1, 0}, // CTaskComplexCarDriveMissionFleeScene D0
    {"_ZN34CTaskComplexCarDriveMissionKillPedD0Ev", 0, 0, 1, 0}, // CTaskComplexCarDriveMissionKillPed D0
    {"_ZN26CTaskComplexCarDriveWanderD0Ev", 0, 0, 1, 0}, // CTaskComplexCarDriveWander D0
    {"_ZN26CTaskComplexCarDriveWanderD1Ev", 1, 0, 1, 0}, // CTaskComplexCarDriveWander D1
    {"_ZN26CTaskComplexCarDriveWanderD2Ev", 1, 0, 1, 0}, // CTaskComplexCarDriveWander D2
    {"_ZN31CTaskComplexCarSlowBeDraggedOutD0Ev", 0, 0, 1, 0}, // CTaskComplexCarSlowBeDraggedOut D0
    {"_ZN31CTaskComplexCarSlowBeDraggedOutD1Ev", 1, 0, 1, 0}, // CTaskComplexCarSlowBeDraggedOut D1
    {"_ZN31CTaskComplexCarSlowBeDraggedOutD2Ev", 1, 0, 1, 0}, // CTaskComplexCarSlowBeDraggedOut D2
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpD0Ev", 0, 0, 1, 0}, // CTaskComplexCarSlowBeDraggedOutAndStandUp D0
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpD1Ev", 1, 0, 1, 0}, // CTaskComplexCarSlowBeDraggedOutAndStandUp D1
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpD2Ev", 1, 0, 1, 0}, // CTaskComplexCarSlowBeDraggedOutAndStandUp D2
    {"_ZN16CTaskComplexChatD0Ev", 0, 0, 1, 0}, // CTaskComplexChat D0
    {"_ZN16CTaskComplexChatD1Ev", 1, 0, 1, 0}, // CTaskComplexChat D1
    {"_ZN16CTaskComplexChatD2Ev", 1, 0, 1, 0}, // CTaskComplexChat D2
    {"_ZN17CTaskComplexClimbD0Ev", 0, 0, 1, 0}, // CTaskComplexClimb D0
    {"_ZN20CTaskComplexCopInCarD0Ev", 0, 0, 1, 0}, // CTaskComplexCopInCar D0
    {"_ZN20CTaskComplexCopInCarD1Ev", 1, 0, 1, 0}, // CTaskComplexCopInCar D1
    {"_ZN20CTaskComplexCopInCarD2Ev", 1, 0, 1, 0}, // CTaskComplexCopInCar D2
    {"_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingD0Ev", 0, 0, 1, 0}, // CTaskComplexCrossRoadLookAndAchieveHeading D0
    {"_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingD1Ev", 1, 0, 1, 0}, // CTaskComplexCrossRoadLookAndAchieveHeading D1
    {"_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingD2Ev", 1, 0, 1, 0}, // CTaskComplexCrossRoadLookAndAchieveHeading D2
    {"_ZN22CTaskComplexDestroyCarD0Ev", 0, 0, 1, 0}, // CTaskComplexDestroyCar D0
    {"_ZN22CTaskComplexDestroyCarD1Ev", 1, 0, 1, 0}, // CTaskComplexDestroyCar D1
    {"_ZN22CTaskComplexDestroyCarD2Ev", 1, 0, 1, 0}, // CTaskComplexDestroyCar D2
    {"_ZN27CTaskComplexDestroyCarArmedD0Ev", 0, 0, 1, 0}, // CTaskComplexDestroyCarArmed D0
    {"_ZN27CTaskComplexDestroyCarArmedD1Ev", 1, 0, 1, 0}, // CTaskComplexDestroyCarArmed D1
    {"_ZN27CTaskComplexDestroyCarArmedD2Ev", 1, 0, 1, 0}, // CTaskComplexDestroyCarArmed D2
    {"_ZN27CTaskComplexDestroyCarMeleeD0Ev", 0, 0, 1, 0}, // CTaskComplexDestroyCarMelee D0
    {"_ZN27CTaskComplexDestroyCarMeleeD1Ev", 1, 0, 1, 0}, // CTaskComplexDestroyCarMelee D1
    {"_ZN27CTaskComplexDestroyCarMeleeD2Ev", 1, 0, 1, 0}, // CTaskComplexDestroyCarMelee D2
    {"_ZN42CTaskComplexDiveFromAttachedEntityAndGetUpD0Ev", 0, 0, 1, 0}, // CTaskComplexDiveFromAttachedEntityAndGetUp D0
    {"_ZN26CTaskComplexDragPedFromCarD0Ev", 0, 0, 1, 0}, // CTaskComplexDragPedFromCar D0
    {"_ZN26CTaskComplexDragPedFromCarD1Ev", 1, 0, 1, 0}, // CTaskComplexDragPedFromCar D1
    {"_ZN26CTaskComplexDragPedFromCarD2Ev", 1, 0, 1, 0}, // CTaskComplexDragPedFromCar D2
    {"_ZN26CTaskComplexDriveFireTruckD0Ev", 0, 0, 1, 0}, // CTaskComplexDriveFireTruck D0
    {"_ZN26CTaskComplexDriveFireTruckD1Ev", 1, 0, 1, 0}, // CTaskComplexDriveFireTruck D1
    {"_ZN26CTaskComplexDriveFireTruckD2Ev", 1, 0, 1, 0}, // CTaskComplexDriveFireTruck D2
    {"_ZN27CTaskComplexDrivePointRouteD0Ev", 0, 0, 1, 0}, // CTaskComplexDrivePointRoute D0
    {"_ZN27CTaskComplexDrivePointRouteD1Ev", 1, 0, 1, 0}, // CTaskComplexDrivePointRoute D1
    {"_ZN27CTaskComplexDrivePointRouteD2Ev", 1, 0, 1, 0}, // CTaskComplexDrivePointRoute D2
    {"_ZN24CTaskComplexDriveToPointD0Ev", 0, 0, 1, 0}, // CTaskComplexDriveToPoint D0
    {"_ZN24CTaskComplexDriveToPointD1Ev", 1, 0, 1, 0}, // CTaskComplexDriveToPoint D1
    {"_ZN24CTaskComplexDriveToPointD2Ev", 1, 0, 1, 0}, // CTaskComplexDriveToPoint D2
    {"_ZN29CTaskComplexEnterBoatAsDriverD0Ev", 0, 0, 1, 0}, // CTaskComplexEnterBoatAsDriver D0
    {"_ZN29CTaskComplexEnterBoatAsDriverD1Ev", 1, 0, 1, 0}, // CTaskComplexEnterBoatAsDriver D1
    {"_ZN29CTaskComplexEnterBoatAsDriverD2Ev", 1, 0, 1, 0}, // CTaskComplexEnterBoatAsDriver D2
    {"_ZN20CTaskComplexEnterCarD1Ev", 1, 0, 1, 0}, // CTaskComplexEnterCar D1
    {"_ZN20CTaskComplexEnterCarD2Ev", 1, 0, 1, 0}, // CTaskComplexEnterCar D2
    {"_ZN33CTaskComplexEnterCarAsDriverTimedD0Ev", 0, 0, 1, 0}, // CTaskComplexEnterCarAsDriverTimed D0
    {"_ZN33CTaskComplexEnterCarAsDriverTimedD1Ev", 1, 0, 1, 0}, // CTaskComplexEnterCarAsDriverTimed D1
    {"_ZN33CTaskComplexEnterCarAsDriverTimedD2Ev", 1, 0, 1, 0}, // CTaskComplexEnterCarAsDriverTimed D2
    {"_ZN36CTaskComplexEnterCarAsPassengerTimedD0Ev", 0, 0, 1, 0}, // CTaskComplexEnterCarAsPassengerTimed D0
    {"_ZN36CTaskComplexEnterCarAsPassengerTimedD1Ev", 1, 0, 1, 0}, // CTaskComplexEnterCarAsPassengerTimed D1
    {"_ZN36CTaskComplexEnterCarAsPassengerTimedD2Ev", 1, 0, 1, 0}, // CTaskComplexEnterCarAsPassengerTimed D2
    {"_ZN35CTaskComplexEnterCarAsPassengerWaitD0Ev", 0, 0, 1, 0}, // CTaskComplexEnterCarAsPassengerWait D0
    {"_ZN35CTaskComplexEnterCarAsPassengerWaitD1Ev", 1, 0, 1, 0}, // CTaskComplexEnterCarAsPassengerWait D1
    {"_ZN35CTaskComplexEnterCarAsPassengerWaitD2Ev", 1, 0, 1, 0}, // CTaskComplexEnterCarAsPassengerWait D2
    {"_ZN24CTaskComplexEvasiveCowerD0Ev", 0, 0, 1, 0}, // CTaskComplexEvasiveCower D0
    {"_ZN24CTaskComplexEvasiveCowerD1Ev", 1, 0, 1, 0}, // CTaskComplexEvasiveCower D1
    {"_ZN24CTaskComplexEvasiveCowerD2Ev", 1, 0, 1, 0}, // CTaskComplexEvasiveCower D2
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpD0Ev", 0, 0, 1, 0}, // CTaskComplexEvasiveDiveAndGetUp D0
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpD1Ev", 1, 0, 1, 0}, // CTaskComplexEvasiveDiveAndGetUp D1
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpD2Ev", 1, 0, 1, 0}, // CTaskComplexEvasiveDiveAndGetUp D2
    {"_ZN23CTaskComplexEvasiveStepD0Ev", 0, 0, 1, 0}, // CTaskComplexEvasiveStep D0
    {"_ZN23CTaskComplexEvasiveStepD1Ev", 1, 0, 1, 0}, // CTaskComplexEvasiveStep D1
    {"_ZN23CTaskComplexEvasiveStepD2Ev", 1, 0, 1, 0}, // CTaskComplexEvasiveStep D2
    {"_ZN32CTaskComplexExtinguishFireOnFootD0Ev", 0, 0, 1, 0}, // CTaskComplexExtinguishFireOnFoot D0
    {"_ZN32CTaskComplexExtinguishFireOnFootD1Ev", 1, 0, 1, 0}, // CTaskComplexExtinguishFireOnFoot D1
    {"_ZN32CTaskComplexExtinguishFireOnFootD2Ev", 1, 0, 1, 0}, // CTaskComplexExtinguishFireOnFoot D2
    {"_ZN27CTaskComplexExtinguishFiresD0Ev", 0, 0, 1, 0}, // CTaskComplexExtinguishFires D0
    {"_ZN18CTaskComplexFacialD0Ev", 0, 0, 1, 0}, // CTaskComplexFacial D0
    {"_ZN18CTaskComplexFacialD1Ev", 1, 0, 1, 0}, // CTaskComplexFacial D1
    {"_ZN18CTaskComplexFacialD2Ev", 1, 0, 1, 0}, // CTaskComplexFacial D2
    {"_ZN24CTaskComplexFleeAnyMeansD0Ev", 0, 0, 1, 0}, // CTaskComplexFleeAnyMeans D0
    {"_ZN24CTaskComplexFleeAnyMeansD1Ev", 1, 0, 1, 0}, // CTaskComplexFleeAnyMeans D1
    {"_ZN24CTaskComplexFleeAnyMeansD2Ev", 1, 0, 1, 0}, // CTaskComplexFleeAnyMeans D2
    {"_ZN22CTaskComplexFleeEntityD0Ev", 0, 0, 1, 0}, // CTaskComplexFleeEntity D0
    {"_ZN22CTaskComplexFleeEntityD1Ev", 1, 0, 1, 0}, // CTaskComplexFleeEntity D1
    {"_ZN22CTaskComplexFleeEntityD2Ev", 1, 0, 1, 0}, // CTaskComplexFleeEntity D2
    {"_ZN21CTaskComplexFleePointD0Ev", 0, 0, 1, 0}, // CTaskComplexFleePoint D0
    {"_ZN21CTaskComplexFleePointD1Ev", 1, 0, 1, 0}, // CTaskComplexFleePoint D1
    {"_ZN21CTaskComplexFleePointD2Ev", 1, 0, 1, 0}, // CTaskComplexFleePoint D2
    {"_ZN24CTaskComplexFleeShootingD0Ev", 0, 0, 1, 0}, // CTaskComplexFleeShooting D0
    {"_ZN24CTaskComplexFleeShootingD1Ev", 1, 0, 1, 0}, // CTaskComplexFleeShooting D1
    {"_ZN24CTaskComplexFleeShootingD2Ev", 1, 0, 1, 0}, // CTaskComplexFleeShooting D2
    {"_ZN32CTaskComplexFollowLeaderAnyMeansD0Ev", 0, 0, 1, 0}, // CTaskComplexFollowLeaderAnyMeans D0
    {"_ZN32CTaskComplexFollowLeaderAnyMeansD1Ev", 1, 0, 1, 0}, // CTaskComplexFollowLeaderAnyMeans D1
    {"_ZN32CTaskComplexFollowLeaderAnyMeansD2Ev", 1, 0, 1, 0}, // CTaskComplexFollowLeaderAnyMeans D2
    {"_ZN35CTaskComplexFollowLeaderInFormationD0Ev", 0, 0, 1, 0}, // CTaskComplexFollowLeaderInFormation D0
    {"_ZN35CTaskComplexFollowLeaderInFormationD1Ev", 1, 0, 1, 0}, // CTaskComplexFollowLeaderInFormation D1
    {"_ZN35CTaskComplexFollowLeaderInFormationD2Ev", 1, 0, 1, 0}, // CTaskComplexFollowLeaderInFormation D2
    {"_ZN27CTaskComplexFollowNodeRouteD0Ev", 0, 0, 1, 0}, // CTaskComplexFollowNodeRoute D0
    {"_ZN27CTaskComplexFollowNodeRouteD1Ev", 1, 0, 1, 0}, // CTaskComplexFollowNodeRoute D1
    {"_ZN27CTaskComplexFollowNodeRouteD2Ev", 1, 0, 1, 0}, // CTaskComplexFollowNodeRoute D2
    {"_ZN35CTaskComplexFollowNodeRouteShootingD0Ev", 0, 0, 1, 0}, // CTaskComplexFollowNodeRouteShooting D0
    {"_ZN35CTaskComplexFollowNodeRouteShootingD2Ev", 1, 0, 1, 0}, // CTaskComplexFollowNodeRouteShooting D2
    {"_ZN29CTaskComplexFollowPatrolRouteD0Ev", 0, 0, 1, 0}, // CTaskComplexFollowPatrolRoute D0
    {"_ZN29CTaskComplexFollowPatrolRouteD1Ev", 1, 0, 1, 0}, // CTaskComplexFollowPatrolRoute D1
    {"_ZN29CTaskComplexFollowPatrolRouteD2Ev", 1, 0, 1, 0}, // CTaskComplexFollowPatrolRoute D2
    {"_ZN30CTaskComplexFollowPedFootstepsD0Ev", 0, 0, 1, 0}, // CTaskComplexFollowPedFootsteps D0
    {"_ZN30CTaskComplexFollowPedFootstepsD1Ev", 1, 0, 1, 0}, // CTaskComplexFollowPedFootsteps D1
    {"_ZN30CTaskComplexFollowPedFootstepsD2Ev", 1, 0, 1, 0}, // CTaskComplexFollowPedFootsteps D2
    {"_ZN28CTaskComplexFollowPointRouteD0Ev", 0, 0, 1, 0}, // CTaskComplexFollowPointRoute D0
    {"_ZN28CTaskComplexFollowPointRouteD1Ev", 1, 0, 1, 0}, // CTaskComplexFollowPointRoute D1
    {"_ZN28CTaskComplexFollowPointRouteD2Ev", 1, 0, 1, 0}, // CTaskComplexFollowPointRoute D2
    {"_ZN24CTaskComplexGangFollowerD0Ev", 0, 0, 1, 0}, // CTaskComplexGangFollower D0
    {"_ZN24CTaskComplexGangFollowerD1Ev", 1, 0, 1, 0}, // CTaskComplexGangFollower D1
    {"_ZN24CTaskComplexGangFollowerD2Ev", 1, 0, 1, 0}, // CTaskComplexGangFollower D2
    {"_ZN27CTaskComplexGangJoinRespondD0Ev", 0, 0, 1, 0}, // CTaskComplexGangJoinRespond D0
    {"_ZN27CTaskComplexGangJoinRespondD1Ev", 1, 0, 1, 0}, // CTaskComplexGangJoinRespond D1
    {"_ZN27CTaskComplexGangJoinRespondD2Ev", 1, 0, 1, 0}, // CTaskComplexGangJoinRespond D2
    {"_ZN22CTaskComplexGangLeaderD0Ev", 0, 0, 1, 0}, // CTaskComplexGangLeader D0
    {"_ZN22CTaskComplexGangLeaderD1Ev", 1, 0, 1, 0}, // CTaskComplexGangLeader D1
    {"_ZN22CTaskComplexGangLeaderD2Ev", 1, 0, 1, 0}, // CTaskComplexGangLeader D2
    {"_ZN25CTaskComplexGetOnBoatSeatD0Ev", 0, 0, 1, 0}, // CTaskComplexGetOnBoatSeat D0
    {"_ZN25CTaskComplexGetOnBoatSeatD1Ev", 1, 0, 1, 0}, // CTaskComplexGetOnBoatSeat D1
    {"_ZN25CTaskComplexGetOnBoatSeatD2Ev", 1, 0, 1, 0}, // CTaskComplexGetOnBoatSeat D2
    {"_ZN26CTaskComplexGoPickUpEntityD0Ev", 0, 0, 1, 0}, // CTaskComplexGoPickUpEntity D0
    {"_ZN26CTaskComplexGoPickUpEntityD1Ev", 1, 0, 1, 0}, // CTaskComplexGoPickUpEntity D1
    {"_ZN26CTaskComplexGoPickUpEntityD2Ev", 1, 0, 1, 0}, // CTaskComplexGoPickUpEntity D2
    {"_ZN25CTaskComplexGoToAttractorD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToAttractor D0
    {"_ZN25CTaskComplexGoToAttractorD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToAttractor D1
    {"_ZN25CTaskComplexGoToAttractorD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToAttractor D2
    {"_ZN33CTaskComplexGoToBoatSteeringWheelD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToBoatSteeringWheel D0
    {"_ZN33CTaskComplexGoToBoatSteeringWheelD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToBoatSteeringWheel D1
    {"_ZN33CTaskComplexGoToBoatSteeringWheelD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToBoatSteeringWheel D2
    {"_ZN36CTaskComplexGoToCarDoorAndStandStillD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToCarDoorAndStandStill D0
    {"_ZN36CTaskComplexGoToCarDoorAndStandStillD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToCarDoorAndStandStill D1
    {"_ZN36CTaskComplexGoToCarDoorAndStandStillD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToCarDoorAndStandStill D2
    {"_ZN27CTaskComplexGoToPointAimingD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToPointAiming D0
    {"_ZN27CTaskComplexGoToPointAimingD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAiming D1
    {"_ZN27CTaskComplexGoToPointAimingD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAiming D2
    {"_ZN34CTaskComplexGoToPointAndStandStillD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToPointAndStandStill D0
    {"_ZN34CTaskComplexGoToPointAndStandStillD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAndStandStill D1
    {"_ZN34CTaskComplexGoToPointAndStandStillD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAndStandStill D2
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading D0
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading D1
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading D2
    {"_ZN39CTaskComplexGoToPointAndStandStillTimedD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToPointAndStandStillTimed D0
    {"_ZN39CTaskComplexGoToPointAndStandStillTimedD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAndStandStillTimed D1
    {"_ZN39CTaskComplexGoToPointAndStandStillTimedD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAndStandStillTimed D2
    {"_ZN29CTaskComplexGoToPointAnyMeansD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToPointAnyMeans D0
    {"_ZN29CTaskComplexGoToPointAnyMeansD1Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAnyMeans D1
    {"_ZN29CTaskComplexGoToPointAnyMeansD2Ev", 1, 0, 1, 0}, // CTaskComplexGoToPointAnyMeans D2
    {"_ZN29CTaskComplexGoToPointShootingD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToPointShooting D0
    {"_ZN48CTaskComplexGoToPointUntilCollisionAndStandStillD0Ev", 0, 0, 1, 0}, // CTaskComplexGoToPointUntilCollisionAndStandStill D0
    {"_ZN28CTaskComplexHitByGunResponseD0Ev", 0, 0, 1, 0}, // CTaskComplexHitByGunResponse D0
    {"_ZN25CTaskComplexHitPedWithCarD0Ev", 0, 0, 1, 0}, // CTaskComplexHitPedWithCar D0
    {"_ZN25CTaskComplexHitPedWithCarD1Ev", 1, 0, 1, 0}, // CTaskComplexHitPedWithCar D1
    {"_ZN25CTaskComplexHitPedWithCarD2Ev", 1, 0, 1, 0}, // CTaskComplexHitPedWithCar D2
    {"_ZN23CTaskComplexHitResponseD0Ev", 0, 0, 1, 0}, // CTaskComplexHitResponse D0
    {"_ZN30CTaskComplexInvestigateDeadPedD0Ev", 0, 0, 1, 0}, // CTaskComplexInvestigateDeadPed D0
    {"_ZN30CTaskComplexInvestigateDeadPedD1Ev", 1, 0, 1, 0}, // CTaskComplexInvestigateDeadPed D1
    {"_ZN30CTaskComplexInvestigateDeadPedD2Ev", 1, 0, 1, 0}, // CTaskComplexInvestigateDeadPed D2
    {"_ZN34CTaskComplexInvestigateDisturbanceD0Ev", 0, 0, 1, 0}, // CTaskComplexInvestigateDisturbance D0
    {"_ZN34CTaskComplexInvestigateDisturbanceD1Ev", 1, 0, 1, 0}, // CTaskComplexInvestigateDisturbance D1
    {"_ZN34CTaskComplexInvestigateDisturbanceD2Ev", 1, 0, 1, 0}, // CTaskComplexInvestigateDisturbance D2
    {"_ZN26CTaskComplexKillAllThreatsD0Ev", 0, 0, 1, 0}, // CTaskComplexKillAllThreats D0
    {"_ZN26CTaskComplexKillAllThreatsD1Ev", 1, 0, 1, 0}, // CTaskComplexKillAllThreats D1
    {"_ZN26CTaskComplexKillAllThreatsD2Ev", 1, 0, 1, 0}, // CTaskComplexKillAllThreats D2
    {"_ZN24CTaskComplexKillCriminalD0Ev", 0, 0, 1, 0}, // CTaskComplexKillCriminal D0
    {"_ZN24CTaskComplexKillCriminalD1Ev", 1, 0, 1, 0}, // CTaskComplexKillCriminal D1
    {"_ZN24CTaskComplexKillCriminalD2Ev", 1, 0, 1, 0}, // CTaskComplexKillCriminal D2
    {"_ZN27CTaskComplexKillPedFromBoatD0Ev", 0, 0, 1, 0}, // CTaskComplexKillPedFromBoat D0
    {"_ZN27CTaskComplexKillPedFromBoatD1Ev", 1, 0, 1, 0}, // CTaskComplexKillPedFromBoat D1
    {"_ZN27CTaskComplexKillPedFromBoatD2Ev", 1, 0, 1, 0}, // CTaskComplexKillPedFromBoat D2
    {"_ZN30CTaskComplexKillPedGroupOnFootD0Ev", 0, 0, 1, 0}, // CTaskComplexKillPedGroupOnFoot D0
    {"_ZN30CTaskComplexKillPedGroupOnFootD1Ev", 1, 0, 1, 0}, // CTaskComplexKillPedGroupOnFoot D1
    {"_ZN30CTaskComplexKillPedGroupOnFootD2Ev", 1, 0, 1, 0}, // CTaskComplexKillPedGroupOnFoot D2
    {"_ZN25CTaskComplexKillPedOnFootD0Ev", 0, 0, 1, 0}, // CTaskComplexKillPedOnFoot D0
    {"_ZN25CTaskComplexKillPedOnFootD1Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFoot D1
    {"_ZN25CTaskComplexKillPedOnFootD2Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFoot D2
    {"_ZN30CTaskComplexKillPedOnFootArmedD0Ev", 0, 0, 1, 0}, // CTaskComplexKillPedOnFootArmed D0
    {"_ZN30CTaskComplexKillPedOnFootArmedD1Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFootArmed D1
    {"_ZN30CTaskComplexKillPedOnFootArmedD2Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFootArmed D2
    {"_ZN30CTaskComplexKillPedOnFootMeleeD0Ev", 0, 0, 1, 0}, // CTaskComplexKillPedOnFootMelee D0
    {"_ZN30CTaskComplexKillPedOnFootMeleeD1Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFootMelee D1
    {"_ZN30CTaskComplexKillPedOnFootMeleeD2Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFootMelee D2
    {"_ZN32CTaskComplexKillPedOnFootStealthD0Ev", 0, 0, 1, 0}, // CTaskComplexKillPedOnFootStealth D0
    {"_ZN32CTaskComplexKillPedOnFootStealthD1Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFootStealth D1
    {"_ZN32CTaskComplexKillPedOnFootStealthD2Ev", 1, 0, 1, 0}, // CTaskComplexKillPedOnFootStealth D2
    {"_ZN23CTaskComplexLeaveAnyCarD0Ev", 0, 0, 1, 0}, // CTaskComplexLeaveAnyCar D0
    {"_ZN21CTaskComplexLeaveBoatD0Ev", 0, 0, 1, 0}, // CTaskComplexLeaveBoat D0
    {"_ZN21CTaskComplexLeaveBoatD1Ev", 1, 0, 1, 0}, // CTaskComplexLeaveBoat D1
    {"_ZN21CTaskComplexLeaveBoatD2Ev", 1, 0, 1, 0}, // CTaskComplexLeaveBoat D2
    {"_ZN20CTaskComplexLeaveCarD0Ev", 0, 0, 1, 0}, // CTaskComplexLeaveCar D0
    {"_ZN20CTaskComplexLeaveCarD1Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCar D1
    {"_ZN20CTaskComplexLeaveCarD2Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCar D2
    {"_ZN26CTaskComplexLeaveCarAndDieD0Ev", 0, 0, 1, 0}, // CTaskComplexLeaveCarAndDie D0
    {"_ZN27CTaskComplexLeaveCarAndFleeD0Ev", 0, 0, 1, 0}, // CTaskComplexLeaveCarAndFlee D0
    {"_ZN27CTaskComplexLeaveCarAndFleeD1Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCarAndFlee D1
    {"_ZN27CTaskComplexLeaveCarAndFleeD2Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCarAndFlee D2
    {"_ZN29CTaskComplexLeaveCarAndWanderD0Ev", 0, 0, 1, 0}, // CTaskComplexLeaveCarAndWander D0
    {"_ZN29CTaskComplexLeaveCarAndWanderD1Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCarAndWander D1
    {"_ZN29CTaskComplexLeaveCarAndWanderD2Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCarAndWander D2
    {"_ZN35CTaskComplexLeaveCarAsPassengerWaitD0Ev", 0, 0, 1, 0}, // CTaskComplexLeaveCarAsPassengerWait D0
    {"_ZN35CTaskComplexLeaveCarAsPassengerWaitD1Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCarAsPassengerWait D1
    {"_ZN35CTaskComplexLeaveCarAsPassengerWaitD2Ev", 1, 0, 1, 0}, // CTaskComplexLeaveCarAsPassengerWait D2
    {"_ZN32CTaskComplexMedicTreatInjuredPedD0Ev", 0, 0, 1, 0}, // CTaskComplexMedicTreatInjuredPed D0
    {"_ZN32CTaskComplexMedicTreatInjuredPedD1Ev", 1, 0, 1, 0}, // CTaskComplexMedicTreatInjuredPed D1
    {"_ZN32CTaskComplexMedicTreatInjuredPedD2Ev", 1, 0, 1, 0}, // CTaskComplexMedicTreatInjuredPed D2
    {"_ZN27CTaskComplexMoveBackAndJumpD0Ev", 0, 0, 1, 0}, // CTaskComplexMoveBackAndJump D0
    {"_ZN19CTaskComplexPartnerD1Ev", 1, 0, 1, 0}, // CTaskComplexPartner D1
    {"_ZN19CTaskComplexPartnerD2Ev", 1, 0, 1, 0}, // CTaskComplexPartner D2
    {"_ZN23CTaskComplexPartnerChatD0Ev", 0, 0, 1, 0}, // CTaskComplexPartnerChat D0
    {"_ZN23CTaskComplexPartnerChatD1Ev", 1, 0, 1, 0}, // CTaskComplexPartnerChat D1
    {"_ZN23CTaskComplexPartnerChatD2Ev", 1, 0, 1, 0}, // CTaskComplexPartnerChat D2
    {"_ZN25CTaskComplexPolicePursuitD0Ev", 0, 0, 1, 0}, // CTaskComplexPolicePursuit D0
    {"_ZN25CTaskComplexPolicePursuitD1Ev", 1, 0, 1, 0}, // CTaskComplexPolicePursuit D1
    {"_ZN25CTaskComplexPolicePursuitD2Ev", 1, 0, 1, 0}, // CTaskComplexPolicePursuit D2
    {"_ZN26CTaskComplexPresentIDToCopD0Ev", 0, 0, 1, 0}, // CTaskComplexPresentIDToCop D0
    {"_ZN26CTaskComplexPresentIDToCopD1Ev", 1, 0, 1, 0}, // CTaskComplexPresentIDToCop D1
    {"_ZN26CTaskComplexPresentIDToCopD2Ev", 1, 0, 1, 0}, // CTaskComplexPresentIDToCop D2
    {"_ZN25CTaskComplexReactToAttackD0Ev", 0, 0, 1, 0}, // CTaskComplexReactToAttack D0
    {"_ZN25CTaskComplexReactToAttackD1Ev", 1, 0, 1, 0}, // CTaskComplexReactToAttack D1
    {"_ZN25CTaskComplexReactToAttackD2Ev", 1, 0, 1, 0}, // CTaskComplexReactToAttack D2
    {"_ZN29CTaskComplexReactToGunAimedAtD0Ev", 0, 0, 1, 0}, // CTaskComplexReactToGunAimedAt D0
    {"_ZN29CTaskComplexReactToGunAimedAtD1Ev", 1, 0, 1, 0}, // CTaskComplexReactToGunAimedAt D1
    {"_ZN29CTaskComplexReactToGunAimedAtD2Ev", 1, 0, 1, 0}, // CTaskComplexReactToGunAimedAt D2
    {"_ZN20CTaskComplexRoadRageD0Ev", 0, 0, 1, 0}, // CTaskComplexRoadRage D0
    {"_ZN20CTaskComplexRoadRageD1Ev", 1, 0, 1, 0}, // CTaskComplexRoadRage D1
    {"_ZN20CTaskComplexRoadRageD2Ev", 1, 0, 1, 0}, // CTaskComplexRoadRage D2
    {"_ZN32CTaskComplexScreamInCarThenLeaveD0Ev", 0, 0, 1, 0}, // CTaskComplexScreamInCarThenLeave D0
    {"_ZN32CTaskComplexScreamInCarThenLeaveD1Ev", 1, 0, 1, 0}, // CTaskComplexScreamInCarThenLeave D1
    {"_ZN32CTaskComplexScreamInCarThenLeaveD2Ev", 1, 0, 1, 0}, // CTaskComplexScreamInCarThenLeave D2
    {"_ZN36CTaskComplexSeekCoverUntilTargetDeadD0Ev", 0, 0, 1, 0}, // CTaskComplexSeekCoverUntilTargetDead D0
    {"_ZN36CTaskComplexSeekCoverUntilTargetDeadD1Ev", 1, 0, 1, 0}, // CTaskComplexSeekCoverUntilTargetDead D1
    {"_ZN36CTaskComplexSeekCoverUntilTargetDeadD2Ev", 1, 0, 1, 0}, // CTaskComplexSeekCoverUntilTargetDead D2
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator> D0
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator> D2
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving> D0
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving> D2
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface> D0
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface> D2
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos> D0
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos> D2
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset> D0
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset> D2
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard> D0
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard> D2
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId> D0
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId> D2
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset> D0
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset> D2
    {"_ZN28CTaskComplexSeekEntityAimingD0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntityAiming D0
    {"_ZN28CTaskComplexSeekEntityAimingD1Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntityAiming D1
    {"_ZN28CTaskComplexSeekEntityAimingD2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntityAiming D2
    {"_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetED0Ev", 0, 0, 1, 0}, // CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculatorXYOffset> D0
    {"_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetED2Ev", 1, 0, 1, 0}, // CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculatorXYOffset> D2
    {"_ZN20CTaskComplexSequenceD0Ev", 0, 0, 1, 0}, // CTaskComplexSequence D0
    {"_ZN24CTaskComplexShuffleSeatsD0Ev", 0, 0, 1, 0}, // CTaskComplexShuffleSeats D0
    {"_ZN24CTaskComplexShuffleSeatsD1Ev", 1, 0, 1, 0}, // CTaskComplexShuffleSeats D1
    {"_ZN24CTaskComplexShuffleSeatsD2Ev", 1, 0, 1, 0}, // CTaskComplexShuffleSeats D2
    {"_ZN23CTaskComplexSignalAtPedD0Ev", 0, 0, 1, 0}, // CTaskComplexSignalAtPed D0
    {"_ZN23CTaskComplexSignalAtPedD1Ev", 1, 0, 1, 0}, // CTaskComplexSignalAtPed D1
    {"_ZN23CTaskComplexSignalAtPedD2Ev", 1, 0, 1, 0}, // CTaskComplexSignalAtPed D2
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUpD0Ev", 0, 0, 1, 0}, // CTaskComplexSitDownThenIdleThenStandUp D0
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUpD1Ev", 1, 0, 1, 0}, // CTaskComplexSitDownThenIdleThenStandUp D1
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUpD2Ev", 1, 0, 1, 0}, // CTaskComplexSitDownThenIdleThenStandUp D2
    {"_ZN27CTaskComplexSmartFleeEntityD0Ev", 0, 0, 1, 0}, // CTaskComplexSmartFleeEntity D0
    {"_ZN27CTaskComplexSmartFleeEntityD1Ev", 1, 0, 1, 0}, // CTaskComplexSmartFleeEntity D1
    {"_ZN27CTaskComplexSmartFleeEntityD2Ev", 1, 0, 1, 0}, // CTaskComplexSmartFleeEntity D2
    {"_ZN26CTaskComplexSmartFleePointD0Ev", 0, 0, 1, 0}, // CTaskComplexSmartFleePoint D0
    {"_ZN26CTaskComplexSmartFleePointD1Ev", 1, 0, 1, 0}, // CTaskComplexSmartFleePoint D1
    {"_ZN26CTaskComplexSmartFleePointD2Ev", 1, 0, 1, 0}, // CTaskComplexSmartFleePoint D2
    {"_ZN22CTaskComplexStareAtPedD0Ev", 0, 0, 1, 0}, // CTaskComplexStareAtPed D0
    {"_ZN22CTaskComplexStareAtPedD1Ev", 1, 0, 1, 0}, // CTaskComplexStareAtPed D1
    {"_ZN22CTaskComplexStareAtPedD2Ev", 1, 0, 1, 0}, // CTaskComplexStareAtPed D2
    {"_ZN20CTaskComplexStealCarD0Ev", 0, 0, 1, 0}, // CTaskComplexStealCar D0
    {"_ZN20CTaskComplexStealCarD1Ev", 1, 0, 1, 0}, // CTaskComplexStealCar D1
    {"_ZN20CTaskComplexStealCarD2Ev", 1, 0, 1, 0}, // CTaskComplexStealCar D2
    {"_ZN22CTaskComplexStuckInAirD0Ev", 0, 0, 1, 0}, // CTaskComplexStuckInAir D0
    {"_ZN20CTaskComplexSunbatheD0Ev", 0, 0, 1, 0}, // CTaskComplexSunbathe D0
    {"_ZN20CTaskComplexSunbatheD1Ev", 1, 0, 1, 0}, // CTaskComplexSunbathe D1
    {"_ZN20CTaskComplexSunbatheD2Ev", 1, 0, 1, 0}, // CTaskComplexSunbathe D2
    {"_ZN23CTaskComplexTrackEntityD0Ev", 0, 0, 1, 0}, // CTaskComplexTrackEntity D0
    {"_ZN23CTaskComplexTrackEntityD1Ev", 1, 0, 1, 0}, // CTaskComplexTrackEntity D1
    {"_ZN23CTaskComplexTrackEntityD2Ev", 1, 0, 1, 0}, // CTaskComplexTrackEntity D2
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordD0Ev", 0, 0, 1, 0}, // CTaskComplexTurnToFaceEntityOrCoord D0
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordD1Ev", 1, 0, 1, 0}, // CTaskComplexTurnToFaceEntityOrCoord D1
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordD2Ev", 1, 0, 1, 0}, // CTaskComplexTurnToFaceEntityOrCoord D2
    {"_ZN24CTaskComplexUseAttractorD0Ev", 0, 0, 1, 0}, // CTaskComplexUseAttractor D0
    {"_ZN24CTaskComplexUseAttractorD1Ev", 1, 0, 1, 0}, // CTaskComplexUseAttractor D1
    {"_ZN24CTaskComplexUseAttractorD2Ev", 1, 0, 1, 0}, // CTaskComplexUseAttractor D2
    {"_ZN31CTaskComplexUseAttractorPartnerD0Ev", 0, 0, 1, 0}, // CTaskComplexUseAttractorPartner D0
    {"_ZN31CTaskComplexUseAttractorPartnerD1Ev", 1, 0, 1, 0}, // CTaskComplexUseAttractorPartner D1
    {"_ZN31CTaskComplexUseAttractorPartnerD2Ev", 1, 0, 1, 0}, // CTaskComplexUseAttractorPartner D2
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorD0Ev", 0, 0, 1, 0}, // CTaskComplexUseClosestFreeScriptedAttractor D0
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorD1Ev", 1, 0, 1, 0}, // CTaskComplexUseClosestFreeScriptedAttractor D1
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorD2Ev", 1, 0, 1, 0}, // CTaskComplexUseClosestFreeScriptedAttractor D2
    {"_ZN46CTaskComplexUseClosestFreeScriptedAttractorRunD0Ev", 0, 0, 1, 0}, // CTaskComplexUseClosestFreeScriptedAttractorRun D0
    {"_ZN49CTaskComplexUseClosestFreeScriptedAttractorSprintD0Ev", 0, 0, 1, 0}, // CTaskComplexUseClosestFreeScriptedAttractorSprint D0
    {"_ZN21CTaskComplexUseEffectD0Ev", 0, 0, 1, 0}, // CTaskComplexUseEffect D0
    {"_ZN21CTaskComplexUseEffectD1Ev", 1, 0, 1, 0}, // CTaskComplexUseEffect D1
    {"_ZN21CTaskComplexUseEffectD2Ev", 1, 0, 1, 0}, // CTaskComplexUseEffect D2
    {"_ZN28CTaskComplexUseEffectRunningD0Ev", 0, 0, 1, 0}, // CTaskComplexUseEffectRunning D0
    {"_ZN30CTaskComplexUseEffectSprintingD0Ev", 0, 0, 1, 0}, // CTaskComplexUseEffectSprinting D0
    {"_ZN24CTaskComplexUseEntryExitD0Ev", 0, 0, 1, 0}, // CTaskComplexUseEntryExit D0
    {"_ZN22CTaskComplexUseGogglesD0Ev", 0, 0, 1, 0}, // CTaskComplexUseGoggles D0
    {"_ZN26CTaskComplexUseMobilePhoneD0Ev", 0, 0, 1, 0}, // CTaskComplexUseMobilePhone D0
    {"_ZN26CTaskComplexUseMobilePhoneD1Ev", 1, 0, 1, 0}, // CTaskComplexUseMobilePhone D1
    {"_ZN26CTaskComplexUseMobilePhoneD2Ev", 1, 0, 1, 0}, // CTaskComplexUseMobilePhone D2
    {"_ZN30CTaskComplexUsePairedAttractorD0Ev", 0, 0, 1, 0}, // CTaskComplexUsePairedAttractor D0
    {"_ZN30CTaskComplexUsePairedAttractorD1Ev", 1, 0, 1, 0}, // CTaskComplexUsePairedAttractor D1
    {"_ZN30CTaskComplexUsePairedAttractorD2Ev", 1, 0, 1, 0}, // CTaskComplexUsePairedAttractor D2
    {"_ZN32CTaskComplexUseScriptedAttractorD0Ev", 0, 0, 1, 0}, // CTaskComplexUseScriptedAttractor D0
    {"_ZN32CTaskComplexUseScriptedAttractorD1Ev", 1, 0, 1, 0}, // CTaskComplexUseScriptedAttractor D1
    {"_ZN32CTaskComplexUseScriptedAttractorD2Ev", 1, 0, 1, 0}, // CTaskComplexUseScriptedAttractor D2
    {"_ZN28CTaskComplexUseScriptedBrainD0Ev", 0, 0, 1, 0}, // CTaskComplexUseScriptedBrain D0
    {"_ZN28CTaskComplexUseScriptedBrainD1Ev", 1, 0, 1, 0}, // CTaskComplexUseScriptedBrain D1
    {"_ZN28CTaskComplexUseScriptedBrainD2Ev", 1, 0, 1, 0}, // CTaskComplexUseScriptedBrain D2
    {"_ZN23CTaskComplexUseSequenceD0Ev", 0, 0, 1, 1}, // CTaskComplexUseSequence D0
    {"_ZN23CTaskComplexUseSequenceD1Ev", 1, 0, 1, 1}, // CTaskComplexUseSequence D1
    {"_ZN23CTaskComplexUseSequenceD2Ev", 1, 0, 1, 1}, // CTaskComplexUseSequence D2
    {"_ZN23CTaskComplexUseSwatRopeD0Ev", 0, 0, 1, 0}, // CTaskComplexUseSwatRope D0
    {"_ZN23CTaskComplexUseSwatRopeD1Ev", 1, 0, 1, 0}, // CTaskComplexUseSwatRope D1
    {"_ZN23CTaskComplexUseSwatRopeD2Ev", 1, 0, 1, 0}, // CTaskComplexUseSwatRope D2
    {"_ZN26CTaskComplexUseWaterCannonD0Ev", 0, 0, 1, 0}, // CTaskComplexUseWaterCannon D0
    {"_ZN26CTaskComplexUseWaterCannonD1Ev", 1, 0, 1, 0}, // CTaskComplexUseWaterCannon D1
    {"_ZN26CTaskComplexUseWaterCannonD2Ev", 1, 0, 1, 0}, // CTaskComplexUseWaterCannon D2
    {"_ZN27CTaskComplexWaitAtAttractorD0Ev", 0, 0, 1, 0}, // CTaskComplexWaitAtAttractor D0
    {"_ZN27CTaskComplexWaitAtAttractorD1Ev", 1, 0, 1, 0}, // CTaskComplexWaitAtAttractor D1
    {"_ZN27CTaskComplexWaitAtAttractorD2Ev", 1, 0, 1, 0}, // CTaskComplexWaitAtAttractor D2
    {"_ZN25CTaskComplexWaitForBackupD0Ev", 0, 0, 1, 0}, // CTaskComplexWaitForBackup D0
    {"_ZN25CTaskComplexWaitForBackupD1Ev", 1, 0, 1, 0}, // CTaskComplexWaitForBackup D1
    {"_ZN25CTaskComplexWaitForBackupD2Ev", 1, 0, 1, 0}, // CTaskComplexWaitForBackup D2
    {"_ZN22CTaskComplexWaitForBusD0Ev", 0, 0, 1, 0}, // CTaskComplexWaitForBus D0
    {"_ZN29CTaskComplexWaitForDryWeatherD0Ev", 0, 0, 1, 0}, // CTaskComplexWaitForDryWeather D0
    {"_ZN28CTaskComplexWalkAlongsidePedD0Ev", 0, 0, 1, 0}, // CTaskComplexWalkAlongsidePed D0
    {"_ZN28CTaskComplexWalkAlongsidePedD1Ev", 1, 0, 1, 0}, // CTaskComplexWalkAlongsidePed D1
    {"_ZN28CTaskComplexWalkAlongsidePedD2Ev", 1, 0, 1, 0}, // CTaskComplexWalkAlongsidePed D2
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptD0Ev", 0, 0, 1, 0}, // CTaskComplexWalkRoundBuildingAttempt D0
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptD1Ev", 1, 0, 1, 0}, // CTaskComplexWalkRoundBuildingAttempt D1
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptD2Ev", 1, 0, 1, 0}, // CTaskComplexWalkRoundBuildingAttempt D2
    {"_ZN24CTaskComplexWalkRoundCarD0Ev", 0, 0, 1, 0}, // CTaskComplexWalkRoundCar D0
    {"_ZN24CTaskComplexWalkRoundCarD1Ev", 1, 0, 1, 0}, // CTaskComplexWalkRoundCar D1
    {"_ZN24CTaskComplexWalkRoundCarD2Ev", 1, 0, 1, 0}, // CTaskComplexWalkRoundCar D2
    {"_ZN27CTaskComplexWalkRoundObjectD0Ev", 0, 0, 1, 0}, // CTaskComplexWalkRoundObject D0
    {"_ZN27CTaskComplexWalkRoundObjectD1Ev", 1, 0, 1, 0}, // CTaskComplexWalkRoundObject D1
    {"_ZN27CTaskComplexWalkRoundObjectD2Ev", 1, 0, 1, 0}, // CTaskComplexWalkRoundObject D2
    {"_ZN18CTaskComplexWanderD1Ev", 1, 0, 1, 0}, // CTaskComplexWander D1
    {"_ZN18CTaskComplexWanderD2Ev", 1, 0, 1, 0}, // CTaskComplexWander D2
    {"_ZN21CTaskComplexWanderCopD0Ev", 0, 0, 1, 0}, // CTaskComplexWanderCop D0
    {"_ZN21CTaskComplexWanderCopD2Ev", 1, 0, 1, 0}, // CTaskComplexWanderCop D2
    {"_ZN26CTaskComplexWanderCriminalD0Ev", 0, 0, 1, 0}, // CTaskComplexWanderCriminal D0
    {"_ZN22CTaskComplexWanderFleeD0Ev", 0, 0, 1, 0}, // CTaskComplexWanderFlee D0
    {"_ZN22CTaskComplexWanderFleeD1Ev", 1, 0, 1, 0}, // CTaskComplexWanderFlee D1
    {"_ZN22CTaskComplexWanderFleeD2Ev", 1, 0, 1, 0}, // CTaskComplexWanderFlee D2
    {"_ZN22CTaskComplexWanderGangD0Ev", 0, 0, 1, 0}, // CTaskComplexWanderGang D0
    {"_ZN23CTaskComplexWanderMedicD0Ev", 0, 0, 1, 0}, // CTaskComplexWanderMedic D0
    {"_ZN28CTaskComplexWanderProstituteD0Ev", 0, 0, 1, 0}, // CTaskComplexWanderProstitute D0
    {"_ZN26CTaskComplexWanderStandardD0Ev", 0, 0, 1, 0}, // CTaskComplexWanderStandard D0
    {"_ZN18CTaskGangHasslePedD0Ev", 0, 0, 1, 0}, // CTaskGangHasslePed D0
    {"_ZN18CTaskGangHasslePedD1Ev", 1, 0, 1, 0}, // CTaskGangHasslePed D1
    {"_ZN18CTaskGangHasslePedD2Ev", 1, 0, 1, 0}, // CTaskGangHasslePed D2
    {"_ZN22CTaskGangHassleVehicleD0Ev", 0, 0, 1, 0}, // CTaskGangHassleVehicle D0
    {"_ZN22CTaskGangHassleVehicleD1Ev", 1, 0, 1, 0}, // CTaskGangHassleVehicle D1
    {"_ZN22CTaskGangHassleVehicleD2Ev", 1, 0, 1, 0}, // CTaskGangHassleVehicle D2
    {"_ZN23CTaskGoToVehicleAndLeanD0Ev", 0, 0, 1, 0}, // CTaskGoToVehicleAndLean D0
    {"_ZN23CTaskGoToVehicleAndLeanD1Ev", 1, 0, 1, 0}, // CTaskGoToVehicleAndLean D1
    {"_ZN23CTaskGoToVehicleAndLeanD2Ev", 1, 0, 1, 0}, // CTaskGoToVehicleAndLean D2
    {"_ZN22CTaskInteriorBeInHouseD0Ev", 0, 0, 1, 0}, // CTaskInteriorBeInHouse D0
    {"_ZN22CTaskInteriorBeInHouseD1Ev", 1, 0, 1, 0}, // CTaskInteriorBeInHouse D1
    {"_ZN22CTaskInteriorBeInHouseD2Ev", 1, 0, 1, 0}, // CTaskInteriorBeInHouse D2
    {"_ZN21CTaskInteriorBeInShopD0Ev", 0, 0, 1, 0}, // CTaskInteriorBeInShop D0
    {"_ZN21CTaskInteriorBeInShopD1Ev", 1, 0, 1, 0}, // CTaskInteriorBeInShop D1
    {"_ZN21CTaskInteriorBeInShopD2Ev", 1, 0, 1, 0}, // CTaskInteriorBeInShop D2
    {"_ZN21CTaskInteriorGoToInfoD0Ev", 0, 0, 1, 0}, // CTaskInteriorGoToInfo D0
    {"_ZN21CTaskInteriorGoToInfoD1Ev", 1, 0, 1, 0}, // CTaskInteriorGoToInfo D1
    {"_ZN21CTaskInteriorGoToInfoD2Ev", 1, 0, 1, 0}, // CTaskInteriorGoToInfo D2
    {"_ZN21CTaskInteriorLieInBedD0Ev", 0, 0, 0, 0}, // CTaskInteriorLieInBed D0
    {"_ZN21CTaskInteriorLieInBedD1Ev", 1, 0, 0, 0}, // CTaskInteriorLieInBed D1
    {"_ZN21CTaskInteriorLieInBedD2Ev", 1, 0, 0, 0}, // CTaskInteriorLieInBed D2
    {"_ZN22CTaskInteriorSitAtDeskD0Ev", 0, 0, 0, 0}, // CTaskInteriorSitAtDesk D0
    {"_ZN22CTaskInteriorSitAtDeskD1Ev", 1, 0, 0, 0}, // CTaskInteriorSitAtDesk D1
    {"_ZN22CTaskInteriorSitAtDeskD2Ev", 1, 0, 0, 0}, // CTaskInteriorSitAtDesk D2
    {"_ZN23CTaskInteriorSitInChairD0Ev", 0, 0, 0, 0}, // CTaskInteriorSitInChair D0
    {"_ZN23CTaskInteriorSitInChairD1Ev", 1, 0, 0, 0}, // CTaskInteriorSitInChair D1
    {"_ZN23CTaskInteriorSitInChairD2Ev", 1, 0, 0, 0}, // CTaskInteriorSitInChair D2
    {"_ZN18CTaskLeanOnVehicleD0Ev", 0, 0, 0, 0}, // CTaskLeanOnVehicle D0
    {"_ZN18CTaskLeanOnVehicleD1Ev", 1, 0, 0, 0}, // CTaskLeanOnVehicle D1
    {"_ZN18CTaskLeanOnVehicleD2Ev", 1, 0, 0, 0}, // CTaskLeanOnVehicle D2
    {"_ZN12CTaskManagerD1Ev", 1, 0, 0, 0, 1}, // CTaskManager D1
    {"_ZN12CTaskManagerD2Ev", 1, 0, 0, 0, 1}, // CTaskManager D2
    {"_ZN17CTaskSimpleAbseilD0Ev", 0, 0, 0, 0}, // CTaskSimpleAbseil D0
    {"_ZN25CTaskSimpleAchieveHeadingD0Ev", 0, 0, 0, 0}, // CTaskSimpleAchieveHeading D0
    {"_ZN25CTaskSimpleAchieveHeadingD1Ev", 1, 0, 0, 0}, // CTaskSimpleAchieveHeading D1
    {"_ZN25CTaskSimpleAchieveHeadingD2Ev", 1, 0, 0, 0}, // CTaskSimpleAchieveHeading D2
    {"_ZN35CTaskSimpleAffectSecondaryBehaviourD0Ev", 0, 0, 0, 0}, // CTaskSimpleAffectSecondaryBehaviour D0
    {"_ZN35CTaskSimpleAffectSecondaryBehaviourD1Ev", 1, 0, 0, 0}, // CTaskSimpleAffectSecondaryBehaviour D1
    {"_ZN35CTaskSimpleAffectSecondaryBehaviourD2Ev", 1, 0, 0, 0}, // CTaskSimpleAffectSecondaryBehaviour D2
    {"_ZN15CTaskSimpleAnimD1Ev", 1, 0, 0, 0}, // CTaskSimpleAnim D1
    {"_ZN15CTaskSimpleAnimD2Ev", 1, 0, 0, 0}, // CTaskSimpleAnim D2
    {"_ZN20CTaskSimpleArrestPedD0Ev", 0, 0, 0, 0}, // CTaskSimpleArrestPed D0
    {"_ZN20CTaskSimpleArrestPedD1Ev", 1, 0, 0, 0}, // CTaskSimpleArrestPed D1
    {"_ZN20CTaskSimpleArrestPedD2Ev", 1, 0, 0, 0}, // CTaskSimpleArrestPed D2
    {"_ZN16CTaskSimpleBeHitD0Ev", 0, 0, 0, 0}, // CTaskSimpleBeHit D0
    {"_ZN16CTaskSimpleBeHitD1Ev", 1, 0, 0, 0}, // CTaskSimpleBeHit D1
    {"_ZN16CTaskSimpleBeHitD2Ev", 1, 0, 0, 0}, // CTaskSimpleBeHit D2
    {"_ZN27CTaskSimpleBeHitWhileMovingD0Ev", 0, 0, 0, 0}, // CTaskSimpleBeHitWhileMoving D0
    {"_ZN27CTaskSimpleBeHitWhileMovingD1Ev", 1, 0, 0, 0}, // CTaskSimpleBeHitWhileMoving D1
    {"_ZN27CTaskSimpleBeHitWhileMovingD2Ev", 1, 0, 0, 0}, // CTaskSimpleBeHitWhileMoving D2
    {"_ZN27CTaskSimpleBeKickedOnGroundD0Ev", 0, 0, 0, 0}, // CTaskSimpleBeKickedOnGround D0
    {"_ZN27CTaskSimpleBeKickedOnGroundD1Ev", 1, 0, 0, 0}, // CTaskSimpleBeKickedOnGround D1
    {"_ZN27CTaskSimpleBeKickedOnGroundD2Ev", 1, 0, 0, 0}, // CTaskSimpleBeKickedOnGround D2
    {"_ZN21CTaskSimpleBikeJackedD0Ev", 0, 0, 0, 0}, // CTaskSimpleBikeJacked D0
    {"_ZN21CTaskSimpleBikeJackedD1Ev", 1, 0, 0, 0}, // CTaskSimpleBikeJacked D1
    {"_ZN21CTaskSimpleBikeJackedD2Ev", 1, 0, 0, 0}, // CTaskSimpleBikeJacked D2
    {"_ZN19CTaskSimpleCarAlignD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarAlign D0
    {"_ZN19CTaskSimpleCarAlignD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarAlign D1
    {"_ZN19CTaskSimpleCarAlignD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarAlign D2
    {"_ZN33CTaskSimpleCarCloseDoorFromInsideD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarCloseDoorFromInside D0
    {"_ZN33CTaskSimpleCarCloseDoorFromInsideD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarCloseDoorFromInside D1
    {"_ZN33CTaskSimpleCarCloseDoorFromInsideD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarCloseDoorFromInside D2
    {"_ZN34CTaskSimpleCarCloseDoorFromOutsideD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarCloseDoorFromOutside D0
    {"_ZN34CTaskSimpleCarCloseDoorFromOutsideD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarCloseDoorFromOutside D1
    {"_ZN34CTaskSimpleCarCloseDoorFromOutsideD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarCloseDoorFromOutside D2
    {"_ZN19CTaskSimpleCarDriveD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarDrive D0
    {"_ZN19CTaskSimpleCarDriveD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarDrive D1
    {"_ZN19CTaskSimpleCarDriveD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarDrive D2
    {"_ZN24CTaskSimpleCarDriveTimedD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarDriveTimed D0
    {"_ZN21CTaskSimpleCarFallOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarFallOut D0
    {"_ZN21CTaskSimpleCarFallOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarFallOut D1
    {"_ZN21CTaskSimpleCarFallOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarFallOut D2
    {"_ZN25CTaskSimpleCarForcePedOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarForcePedOut D0
    {"_ZN25CTaskSimpleCarForcePedOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarForcePedOut D1
    {"_ZN25CTaskSimpleCarForcePedOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarForcePedOut D2
    {"_ZN19CTaskSimpleCarGetInD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarGetIn D0
    {"_ZN19CTaskSimpleCarGetInD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarGetIn D1
    {"_ZN19CTaskSimpleCarGetInD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarGetIn D2
    {"_ZN20CTaskSimpleCarGetOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarGetOut D0
    {"_ZN20CTaskSimpleCarGetOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarGetOut D1
    {"_ZN20CTaskSimpleCarGetOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarGetOut D2
    {"_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse D0
    {"_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse D1
    {"_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse D2
    {"_ZN21CTaskSimpleCarJumpOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarJumpOut D0
    {"_ZN21CTaskSimpleCarJumpOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarJumpOut D1
    {"_ZN21CTaskSimpleCarJumpOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarJumpOut D2
    {"_ZN33CTaskSimpleCarOpenDoorFromOutsideD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarOpenDoorFromOutside D0
    {"_ZN33CTaskSimpleCarOpenDoorFromOutsideD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarOpenDoorFromOutside D1
    {"_ZN33CTaskSimpleCarOpenDoorFromOutsideD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarOpenDoorFromOutside D2
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarOpenLockedDoorFromOutside D0
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarOpenLockedDoorFromOutside D1
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarOpenLockedDoorFromOutside D2
    {"_ZN30CTaskSimpleCarSetPedInAsDriverD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarSetPedInAsDriver D0
    {"_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedInAsDriver D1
    {"_ZN30CTaskSimpleCarSetPedInAsDriverD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedInAsDriver D2
    {"_ZN33CTaskSimpleCarSetPedInAsPassengerD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarSetPedInAsPassenger D0
    {"_ZN33CTaskSimpleCarSetPedInAsPassengerD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedInAsPassenger D1
    {"_ZN33CTaskSimpleCarSetPedInAsPassengerD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedInAsPassenger D2
    {"_ZN23CTaskSimpleCarSetPedOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarSetPedOut D0
    {"_ZN23CTaskSimpleCarSetPedOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedOut D1
    {"_ZN23CTaskSimpleCarSetPedOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedOut D2
    {"_ZN34CTaskSimpleCarSetPedSlowDraggedOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarSetPedSlowDraggedOut D0
    {"_ZN34CTaskSimpleCarSetPedSlowDraggedOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedSlowDraggedOut D1
    {"_ZN34CTaskSimpleCarSetPedSlowDraggedOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetPedSlowDraggedOut D2
    {"_ZN27CTaskSimpleCarSetTempActionD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarSetTempAction D0
    {"_ZN27CTaskSimpleCarSetTempActionD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetTempAction D1
    {"_ZN27CTaskSimpleCarSetTempActionD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarSetTempAction D2
    {"_ZN21CTaskSimpleCarShuffleD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarShuffle D0
    {"_ZN21CTaskSimpleCarShuffleD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarShuffle D1
    {"_ZN21CTaskSimpleCarShuffleD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarShuffle D2
    {"_ZN30CTaskSimpleCarSlowBeDraggedOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarSlowBeDraggedOut D0
    {"_ZN30CTaskSimpleCarSlowBeDraggedOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarSlowBeDraggedOut D1
    {"_ZN30CTaskSimpleCarSlowBeDraggedOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarSlowBeDraggedOut D2
    {"_ZN28CTaskSimpleCarSlowDragPedOutD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarSlowDragPedOut D0
    {"_ZN28CTaskSimpleCarSlowDragPedOutD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarSlowDragPedOut D1
    {"_ZN28CTaskSimpleCarSlowDragPedOutD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarSlowDragPedOut D2
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarWaitForDoorNotToBeInUse D0
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarWaitForDoorNotToBeInUse D1
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarWaitForDoorNotToBeInUse D2
    {"_ZN28CTaskSimpleCarWaitToSlowDownD0Ev", 0, 0, 0, 0}, // CTaskSimpleCarWaitToSlowDown D0
    {"_ZN28CTaskSimpleCarWaitToSlowDownD1Ev", 1, 0, 0, 0}, // CTaskSimpleCarWaitToSlowDown D1
    {"_ZN28CTaskSimpleCarWaitToSlowDownD2Ev", 1, 0, 0, 0}, // CTaskSimpleCarWaitToSlowDown D2
    {"_ZN15CTaskSimpleChatD0Ev", 0, 0, 0, 0}, // CTaskSimpleChat D0
    {"_ZN18CTaskSimpleChokingD0Ev", 0, 0, 0, 0}, // CTaskSimpleChoking D0
    {"_ZN18CTaskSimpleChokingD1Ev", 1, 0, 0, 0}, // CTaskSimpleChoking D1
    {"_ZN18CTaskSimpleChokingD2Ev", 1, 0, 0, 0}, // CTaskSimpleChoking D2
    {"_ZN22CTaskSimpleClearLookAtD0Ev", 0, 0, 0, 0}, // CTaskSimpleClearLookAt D0
    {"_ZN16CTaskSimpleClimbD0Ev", 0, 0, 0, 0}, // CTaskSimpleClimb D0
    {"_ZN16CTaskSimpleClimbD1Ev", 1, 0, 0, 0}, // CTaskSimpleClimb D1
    {"_ZN16CTaskSimpleClimbD2Ev", 1, 0, 0, 0}, // CTaskSimpleClimb D2
    {"_ZN16CTaskSimpleCowerD0Ev", 0, 0, 0, 0}, // CTaskSimpleCower D0
    {"_ZN28CTaskSimpleCreateCarAndGetInD0Ev", 0, 0, 0, 0}, // CTaskSimpleCreateCarAndGetIn D0
    {"_ZN28CTaskSimpleCreateCarAndGetInD1Ev", 1, 0, 0, 0}, // CTaskSimpleCreateCarAndGetIn D1
    {"_ZN28CTaskSimpleCreateCarAndGetInD2Ev", 1, 0, 0, 0}, // CTaskSimpleCreateCarAndGetIn D2
    {"_ZN15CTaskSimpleDeadD0Ev", 0, 0, 0, 0}, // CTaskSimpleDead D0
    {"_ZN19CTaskSimpleDetonateD0Ev", 0, 0, 0, 0}, // CTaskSimpleDetonate D0
    {"_ZN16CTaskSimpleDrownD0Ev", 0, 0, 0, 0}, // CTaskSimpleDrown D0
    {"_ZN16CTaskSimpleDrownD1Ev", 1, 0, 0, 0}, // CTaskSimpleDrown D1
    {"_ZN16CTaskSimpleDrownD2Ev", 1, 0, 0, 0}, // CTaskSimpleDrown D2
    {"_ZN21CTaskSimpleDrownInCarD0Ev", 0, 0, 0, 0}, // CTaskSimpleDrownInCar D0
    {"_ZN15CTaskSimpleDuckD0Ev", 0, 0, 0, 0}, // CTaskSimpleDuck D0
    {"_ZN15CTaskSimpleDuckD1Ev", 1, 0, 0, 0}, // CTaskSimpleDuck D1
    {"_ZN15CTaskSimpleDuckD2Ev", 1, 0, 0, 0}, // CTaskSimpleDuck D2
    {"_ZN33CTaskSimpleDuckWhileShotsWhizzingD0Ev", 0, 0, 0, 0}, // CTaskSimpleDuckWhileShotsWhizzing D0
    {"_ZN33CTaskSimpleDuckWhileShotsWhizzingD1Ev", 1, 0, 0, 0}, // CTaskSimpleDuckWhileShotsWhizzing D1
    {"_ZN33CTaskSimpleDuckWhileShotsWhizzingD2Ev", 1, 0, 0, 0}, // CTaskSimpleDuckWhileShotsWhizzing D2
    {"_ZN22CTaskSimpleEvasiveDiveD0Ev", 0, 0, 0, 0}, // CTaskSimpleEvasiveDive D0
    {"_ZN22CTaskSimpleEvasiveDiveD1Ev", 1, 0, 0, 0}, // CTaskSimpleEvasiveDive D1
    {"_ZN22CTaskSimpleEvasiveDiveD2Ev", 1, 0, 0, 0}, // CTaskSimpleEvasiveDive D2
    {"_ZN22CTaskSimpleEvasiveStepD0Ev", 0, 0, 0, 0}, // CTaskSimpleEvasiveStep D0
    {"_ZN22CTaskSimpleEvasiveStepD1Ev", 1, 0, 0, 0}, // CTaskSimpleEvasiveStep D1
    {"_ZN22CTaskSimpleEvasiveStepD2Ev", 1, 0, 0, 0}, // CTaskSimpleEvasiveStep D2
    {"_ZN17CTaskSimpleFacialD0Ev", 0, 0, 0, 0}, // CTaskSimpleFacial D0
    {"_ZN17CTaskSimpleFacialD1Ev", 1, 0, 0, 0}, // CTaskSimpleFacial D1
    {"_ZN17CTaskSimpleFacialD2Ev", 1, 0, 0, 0}, // CTaskSimpleFacial D2
    {"_ZN16CTaskSimpleFightD0Ev", 0, 0, 0, 0}, // CTaskSimpleFight D0
    {"_ZN16CTaskSimpleFightD1Ev", 1, 0, 0, 0}, // CTaskSimpleFight D1
    {"_ZN16CTaskSimpleFightD2Ev", 1, 0, 0, 0}, // CTaskSimpleFight D2
    {"_ZN26CTaskSimpleFightingControlD0Ev", 0, 0, 0, 0}, // CTaskSimpleFightingControl D0
    {"_ZN26CTaskSimpleFightingControlD1Ev", 1, 0, 0, 0}, // CTaskSimpleFightingControl D1
    {"_ZN26CTaskSimpleFightingControlD2Ev", 1, 0, 0, 0}, // CTaskSimpleFightingControl D2
    {"_ZN22CTaskSimpleFinishBrainD0Ev", 0, 0, 0, 0}, // CTaskSimpleFinishBrain D0
    {"_ZN22CTaskSimpleGangDriveByD0Ev", 0, 0, 0, 0}, // CTaskSimpleGangDriveBy D0
    {"_ZN22CTaskSimpleGangDriveByD1Ev", 1, 0, 0, 0}, // CTaskSimpleGangDriveBy D1
    {"_ZN22CTaskSimpleGangDriveByD2Ev", 1, 0, 0, 0}, // CTaskSimpleGangDriveBy D2
    {"_ZN15CTaskSimpleGoToD1Ev", 1, 0, 0, 0}, // CTaskSimpleGoTo D1
    {"_ZN15CTaskSimpleGoToD2Ev", 1, 0, 0, 0}, // CTaskSimpleGoTo D2
    {"_ZN20CTaskSimpleGoToPointD0Ev", 0, 0, 0, 0}, // CTaskSimpleGoToPoint D0
    {"_ZN20CTaskSimpleGoToPointD1Ev", 1, 0, 0, 0}, // CTaskSimpleGoToPoint D1
    {"_ZN20CTaskSimpleGoToPointD2Ev", 1, 0, 0, 0}, // CTaskSimpleGoToPoint D2
    {"_ZN24CTaskSimpleGoToPointFineD0Ev", 0, 0, 0, 0}, // CTaskSimpleGoToPointFine D0
    {"_ZN24CTaskSimpleGoToPointFineD1Ev", 1, 0, 0, 0}, // CTaskSimpleGoToPointFine D1
    {"_ZN24CTaskSimpleGoToPointFineD2Ev", 1, 0, 0, 0}, // CTaskSimpleGoToPointFine D2
    {"_ZN21CTaskSimpleGunControlD0Ev", 0, 0, 0, 0}, // CTaskSimpleGunControl D0
    {"_ZN21CTaskSimpleGunControlD1Ev", 1, 0, 0, 0}, // CTaskSimpleGunControl D1
    {"_ZN21CTaskSimpleGunControlD2Ev", 1, 0, 0, 0}, // CTaskSimpleGunControl D2
    {"_ZN19CTaskSimpleHailTaxiD0Ev", 0, 0, 0, 0}, // CTaskSimpleHailTaxi D0
    {"_ZN27CTaskSimpleHailTaxiAndPauseD0Ev", 0, 0, 0, 0}, // CTaskSimpleHailTaxiAndPause D0
    {"_ZN18CTaskSimpleHandsUpD0Ev", 0, 0, 0, 0}, // CTaskSimpleHandsUp D0
    {"_ZN28CTaskSimpleHitByGunFromFrontD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitByGunFromFront D0
    {"_ZN27CTaskSimpleHitByGunFromLeftD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitByGunFromLeft D0
    {"_ZN27CTaskSimpleHitByGunFromRearD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitByGunFromRear D0
    {"_ZN28CTaskSimpleHitByGunFromRightD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitByGunFromRight D0
    {"_ZN22CTaskSimpleHitFromBackD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitFromBack D0
    {"_ZN24CTaskSimpleHitFromBehindD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitFromBehind D0
    {"_ZN23CTaskSimpleHitFromFrontD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitFromFront D0
    {"_ZN22CTaskSimpleHitFromLeftD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitFromLeft D0
    {"_ZN23CTaskSimpleHitFromRightD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitFromRight D0
    {"_ZN18CTaskSimpleHitHeadD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitHead D0
    {"_ZN18CTaskSimpleHitHeadD1Ev", 1, 0, 0, 0}, // CTaskSimpleHitHead D1
    {"_ZN18CTaskSimpleHitHeadD2Ev", 1, 0, 0, 0}, // CTaskSimpleHitHead D2
    {"_ZN18CTaskSimpleHitWallD0Ev", 0, 0, 0, 0}, // CTaskSimpleHitWall D0
    {"_ZN21CTaskSimpleHoldEntityD0Ev", 0, 0, 0, 0}, // CTaskSimpleHoldEntity D0
    {"_ZN21CTaskSimpleHoldEntityD1Ev", 1, 0, 0, 0}, // CTaskSimpleHoldEntity D1
    {"_ZN21CTaskSimpleHoldEntityD2Ev", 1, 0, 0, 0}, // CTaskSimpleHoldEntity D2
    {"_ZN25CTaskSimpleHurtPedWithCarD0Ev", 0, 0, 0, 0}, // CTaskSimpleHurtPedWithCar D0
    {"_ZN25CTaskSimpleHurtPedWithCarD1Ev", 1, 0, 0, 0}, // CTaskSimpleHurtPedWithCar D1
    {"_ZN25CTaskSimpleHurtPedWithCarD2Ev", 1, 0, 0, 0}, // CTaskSimpleHurtPedWithCar D2
    {"_ZN18CTaskSimpleIKChainD0Ev", 0, 0, 0, 0}, // CTaskSimpleIKChain D0
    {"_ZN18CTaskSimpleIKChainD1Ev", 1, 0, 0, 0}, // CTaskSimpleIKChain D1
    {"_ZN18CTaskSimpleIKChainD2Ev", 1, 0, 0, 0}, // CTaskSimpleIKChain D2
    {"_ZN19CTaskSimpleIKLookAtD0Ev", 0, 0, 0, 0}, // CTaskSimpleIKLookAt D0
    {"_ZN19CTaskSimpleIKLookAtD1Ev", 1, 0, 0, 0}, // CTaskSimpleIKLookAt D1
    {"_ZN19CTaskSimpleIKLookAtD2Ev", 1, 0, 0, 0}, // CTaskSimpleIKLookAt D2
    {"_ZN20CTaskSimpleIKManagerD0Ev", 0, 0, 0, 0}, // CTaskSimpleIKManager D0
    {"_ZN20CTaskSimpleIKManagerD1Ev", 1, 0, 0, 0}, // CTaskSimpleIKManager D1
    {"_ZN20CTaskSimpleIKManagerD2Ev", 1, 0, 0, 0}, // CTaskSimpleIKManager D2
    {"_ZN21CTaskSimpleIKPointArmD0Ev", 0, 0, 0, 0}, // CTaskSimpleIKPointArm D0
    {"_ZN21CTaskSimpleIKPointArmD1Ev", 1, 0, 0, 0}, // CTaskSimpleIKPointArm D1
    {"_ZN21CTaskSimpleIKPointArmD2Ev", 1, 0, 0, 0}, // CTaskSimpleIKPointArm D2
    {"_ZN16CTaskSimpleInAirD0Ev", 0, 0, 0, 0}, // CTaskSimpleInAir D0
    {"_ZN16CTaskSimpleInAirD1Ev", 1, 0, 0, 0}, // CTaskSimpleInAir D1
    {"_ZN16CTaskSimpleInAirD2Ev", 1, 0, 0, 0}, // CTaskSimpleInAir D2
    {"_ZN18CTaskSimpleJetPackD0Ev", 0, 0, 0, 0}, // CTaskSimpleJetPack D0
    {"_ZN18CTaskSimpleJetPackD1Ev", 1, 0, 0, 0}, // CTaskSimpleJetPack D1
    {"_ZN18CTaskSimpleJetPackD2Ev", 1, 0, 0, 0}, // CTaskSimpleJetPack D2
    {"_ZN15CTaskSimpleJumpD0Ev", 0, 0, 0, 0}, // CTaskSimpleJump D0
    {"_ZN15CTaskSimpleJumpD1Ev", 1, 0, 0, 0}, // CTaskSimpleJump D1
    {"_ZN15CTaskSimpleJumpD2Ev", 1, 0, 0, 0}, // CTaskSimpleJump D2
    {"_ZN25CTaskSimpleKillPedWithCarD0Ev", 0, 0, 0, 0}, // CTaskSimpleKillPedWithCar D0
    {"_ZN25CTaskSimpleKillPedWithCarD1Ev", 1, 0, 0, 0}, // CTaskSimpleKillPedWithCar D1
    {"_ZN25CTaskSimpleKillPedWithCarD2Ev", 1, 0, 0, 0}, // CTaskSimpleKillPedWithCar D2
    {"_ZN20CTaskSimpleLookAboutD0Ev", 0, 0, 0, 0}, // CTaskSimpleLookAbout D0
    {"_ZN15CTaskSimpleNoneD0Ev", 0, 0, 0, 0}, // CTaskSimpleNone D0
    {"_ZN22CTaskSimpleOnEscalatorD0Ev", 0, 0, 0, 0}, // CTaskSimpleOnEscalator D0
    {"_ZN16CTaskSimplePauseD0Ev", 0, 0, 0, 0}, // CTaskSimplePause D0
    {"_ZN21CTaskSimplePickUpBikeD0Ev", 0, 0, 0, 0}, // CTaskSimplePickUpBike D0
    {"_ZN21CTaskSimplePickUpBikeD1Ev", 1, 0, 0, 0}, // CTaskSimplePickUpBike D1
    {"_ZN21CTaskSimplePickUpBikeD2Ev", 1, 0, 0, 0}, // CTaskSimplePickUpBike D2
    {"_ZN23CTaskSimplePickUpEntityD0Ev", 0, 0, 0, 0}, // CTaskSimplePickUpEntity D0
    {"_ZN29CTaskSimplePlayHandSignalAnimD0Ev", 0, 0, 0, 0}, // CTaskSimplePlayHandSignalAnim D0
    {"_ZN29CTaskSimplePlayHandSignalAnimD1Ev", 1, 0, 0, 0}, // CTaskSimplePlayHandSignalAnim D1
    {"_ZN29CTaskSimplePlayHandSignalAnimD2Ev", 1, 0, 0, 0}, // CTaskSimplePlayHandSignalAnim D2
    {"_ZN23CTaskSimplePlayerOnFireD0Ev", 0, 0, 0, 0}, // CTaskSimplePlayerOnFire D0
    {"_ZN23CTaskSimplePlayerOnFireD1Ev", 1, 0, 0, 0}, // CTaskSimplePlayerOnFire D1
    {"_ZN23CTaskSimplePlayerOnFireD2Ev", 1, 0, 0, 0}, // CTaskSimplePlayerOnFire D2
    {"_ZN24CTaskSimplePutDownEntityD0Ev", 0, 0, 0, 0}, // CTaskSimplePutDownEntity D0
    {"_ZN18CTaskSimpleRunAnimD0Ev", 0, 0, 0, 0}, // CTaskSimpleRunAnim D0
    {"_ZN30CTaskSimpleRunAnimLoopedMiddleD0Ev", 0, 0, 0, 0}, // CTaskSimpleRunAnimLoopedMiddle D0
    {"_ZN23CTaskSimpleRunNamedAnimD0Ev", 0, 0, 0, 0}, // CTaskSimpleRunNamedAnim D0
    {"_ZN23CTaskSimpleRunTimedAnimD0Ev", 0, 0, 0, 0}, // CTaskSimpleRunTimedAnim D0
    {"_ZN14CTaskSimpleSayD0Ev", 0, 0, 0, 0}, // CTaskSimpleSay D0
    {"_ZN22CTaskSimpleScratchHeadD0Ev", 0, 0, 0, 0}, // CTaskSimpleScratchHead D0
    {"_ZN31CTaskSimpleSetCharDecisionMakerD0Ev", 0, 0, 0, 0}, // CTaskSimpleSetCharDecisionMaker D0
    {"_ZN39CTaskSimpleSetCharIgnoreWeaponRangeFlagD0Ev", 0, 0, 0, 0}, // CTaskSimpleSetCharIgnoreWeaponRangeFlag D0
    {"_ZN34CTaskSimpleSetKindaStayInSamePlaceD0Ev", 0, 0, 0, 0}, // CTaskSimpleSetKindaStayInSamePlace D0
    {"_ZN29CTaskSimpleSetPedAsAutoDriverD0Ev", 0, 0, 0, 0}, // CTaskSimpleSetPedAsAutoDriver D0
    {"_ZN29CTaskSimpleSetPedAsAutoDriverD1Ev", 1, 0, 0, 0}, // CTaskSimpleSetPedAsAutoDriver D1
    {"_ZN29CTaskSimpleSetPedAsAutoDriverD2Ev", 1, 0, 0, 0}, // CTaskSimpleSetPedAsAutoDriver D2
    {"_ZN29CTaskSimpleSetStayInSamePlaceD0Ev", 0, 0, 0, 0}, // CTaskSimpleSetStayInSamePlace D0
    {"_ZN18CTaskSimpleSitDownD0Ev", 0, 0, 0, 0}, // CTaskSimpleSitDown D0
    {"_ZN18CTaskSimpleSitDownD1Ev", 1, 0, 0, 0}, // CTaskSimpleSitDown D1
    {"_ZN18CTaskSimpleSitDownD2Ev", 1, 0, 0, 0}, // CTaskSimpleSitDown D2
    {"_ZN23CTaskSimpleSlideToCoordD0Ev", 0, 0, 0, 0}, // CTaskSimpleSlideToCoord D0
    {"_ZN23CTaskSimpleSlideToCoordD1Ev", 1, 0, 0, 0}, // CTaskSimpleSlideToCoord D1
    {"_ZN23CTaskSimpleSlideToCoordD2Ev", 1, 0, 0, 0}, // CTaskSimpleSlideToCoord D2
    {"_ZN18CTaskSimpleStandUpD0Ev", 0, 0, 0, 0}, // CTaskSimpleStandUp D0
    {"_ZN18CTaskSimpleStandUpD1Ev", 1, 0, 0, 0}, // CTaskSimpleStandUp D1
    {"_ZN18CTaskSimpleStandUpD2Ev", 1, 0, 0, 0}, // CTaskSimpleStandUp D2
    {"_ZN22CTaskSimpleStealthKillD0Ev", 0, 0, 0, 0}, // CTaskSimpleStealthKill D0
    {"_ZN22CTaskSimpleStealthKillD1Ev", 1, 0, 0, 0}, // CTaskSimpleStealthKill D1
    {"_ZN22CTaskSimpleStealthKillD2Ev", 1, 0, 0, 0}, // CTaskSimpleStealthKill D2
    {"_ZN15CTaskSimpleSwimD0Ev", 0, 0, 0, 0}, // CTaskSimpleSwim D0
    {"_ZN15CTaskSimpleSwimD1Ev", 1, 0, 0, 0}, // CTaskSimpleSwim D1
    {"_ZN15CTaskSimpleSwimD2Ev", 1, 0, 0, 0}, // CTaskSimpleSwim D2
    {"_ZN23CTaskSimpleThrowControlD0Ev", 0, 0, 0, 0}, // CTaskSimpleThrowControl D0
    {"_ZN23CTaskSimpleThrowControlD1Ev", 1, 0, 0, 0}, // CTaskSimpleThrowControl D1
    {"_ZN23CTaskSimpleThrowControlD2Ev", 1, 0, 0, 0}, // CTaskSimpleThrowControl D2
    {"_ZN26CTaskSimpleThrowProjectileD0Ev", 0, 0, 0, 0}, // CTaskSimpleThrowProjectile D0
    {"_ZN26CTaskSimpleThrowProjectileD1Ev", 1, 0, 0, 0}, // CTaskSimpleThrowProjectile D1
    {"_ZN26CTaskSimpleThrowProjectileD2Ev", 1, 0, 0, 0}, // CTaskSimpleThrowProjectile D2
    {"_ZN33CTaskSimpleTogglePedThreatScannerD0Ev", 0, 0, 0, 0}, // CTaskSimpleTogglePedThreatScanner D0
    {"_ZN23CTaskSimpleTriggerEventD0Ev", 0, 0, 0, 0}, // CTaskSimpleTriggerEvent D0
    {"_ZN23CTaskSimpleTriggerEventD2Ev", 1, 0, 0, 0}, // CTaskSimpleTriggerEvent D2
    {"_ZN24CTaskSimpleTriggerLookAtD0Ev", 0, 0, 0, 0}, // CTaskSimpleTriggerLookAt D0
    {"_ZN24CTaskSimpleTriggerLookAtD1Ev", 1, 0, 0, 0}, // CTaskSimpleTriggerLookAt D1
    {"_ZN24CTaskSimpleTriggerLookAtD2Ev", 1, 0, 0, 0}, // CTaskSimpleTriggerLookAt D2
    {"_ZN18CTaskSimpleTurn180D0Ev", 0, 0, 0, 0}, // CTaskSimpleTurn180 D0
    {"_ZN26CTaskSimpleUninterruptableD0Ev", 0, 0, 0, 0}, // CTaskSimpleUninterruptable D0
    {"_ZN17CTaskSimpleUseAtmD0Ev", 0, 0, 0, 0}, // CTaskSimpleUseAtm D0
    {"_ZN17CTaskSimpleUseGunD0Ev", 0, 0, 0, 0}, // CTaskSimpleUseGun D0
    {"_ZN17CTaskSimpleUseGunD1Ev", 1, 0, 0, 0}, // CTaskSimpleUseGun D1
    {"_ZN17CTaskSimpleUseGunD2Ev", 1, 0, 0, 0}, // CTaskSimpleUseGun D2
    {"_ZN21CTaskSimpleWaitForBusD0Ev", 0, 0, 0, 0}, // CTaskSimpleWaitForBus D0
    {"_ZN23CTaskSimpleWaitForPizzaD0Ev", 0, 0, 0, 0}, // CTaskSimpleWaitForPizza D0
    {"_ZN34CTaskSimpleWaitUntilAreaCodesMatchD0Ev", 0, 0, 0, 0}, // CTaskSimpleWaitUntilAreaCodesMatch D0
    {"_ZN34CTaskSimpleWaitUntilAreaCodesMatchD1Ev", 1, 0, 0, 0}, // CTaskSimpleWaitUntilAreaCodesMatch D1
    {"_ZN34CTaskSimpleWaitUntilAreaCodesMatchD2Ev", 1, 0, 0, 0}, // CTaskSimpleWaitUntilAreaCodesMatch D2
    {"_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatchD0Ev", 0, 0, 0, 0}, // CTaskSimpleWaitUntilLeaderAreaCodesMatch D0
    {"_ZN30CTaskSimpleWaitUntilPedIsInCarD0Ev", 0, 0, 0, 0}, // CTaskSimpleWaitUntilPedIsInCar D0
    {"_ZN30CTaskSimpleWaitUntilPedIsInCarD1Ev", 1, 0, 0, 0}, // CTaskSimpleWaitUntilPedIsInCar D1
    {"_ZN30CTaskSimpleWaitUntilPedIsInCarD2Ev", 1, 0, 0, 0}, // CTaskSimpleWaitUntilPedIsInCar D2
    {"_ZN31CTaskSimpleWaitUntilPedIsOutCarD0Ev", 0, 0, 0, 0}, // CTaskSimpleWaitUntilPedIsOutCar D0
    {"_ZN31CTaskSimpleWaitUntilPedIsOutCarD1Ev", 1, 0, 0, 0}, // CTaskSimpleWaitUntilPedIsOutCar D1
    {"_ZN31CTaskSimpleWaitUntilPedIsOutCarD2Ev", 1, 0, 0, 0}, // CTaskSimpleWaitUntilPedIsOutCar D2
};
} // namespace

DT_TEST(tasks_wave6, tasks_w6_dtor_0,
        "_ZN20CTaskAllocatorAttackD0Ev",
        "_ZN20CTaskAllocatorAttackD1Ev",
        "_ZN20CTaskAllocatorAttackD2Ev",
        "_ZN24CTaskAllocatorKillOnFootD0Ev",
        "_ZN24CTaskAllocatorKillOnFootD1Ev",
        "_ZN24CTaskAllocatorKillOnFootD2Ev",
        "_ZN30CTaskAllocatorKillThreatsBasicD0Ev",
        "_ZN30CTaskAllocatorKillThreatsBasicD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 0; k < 8; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_1,
        "_ZN30CTaskAllocatorKillThreatsBasicD2Ev",
        "_ZN41CTaskAllocatorKillThreatsBasicRandomGroupD0Ev",
        "_ZN32CTaskAllocatorKillThreatsDrivebyD0Ev",
        "_ZN32CTaskAllocatorKillThreatsDrivebyD1Ev",
        "_ZN32CTaskAllocatorKillThreatsDrivebyD2Ev",
        "_ZN33CTaskAllocatorPlayerCommandAttackD0Ev",
        "_ZN34CTaskAllocatorPlayerCommandRetreatD0Ev",
        "_ZN21CTaskAllocatorRetreatD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 8; k < 16; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_2,
        "_ZN21CTaskComplexArrestPedD0Ev",
        "_ZN21CTaskComplexArrestPedD1Ev",
        "_ZN21CTaskComplexArrestPedD2Ev",
        "_ZN32CTaskComplexAttractorPartnerWaitD0Ev",
        "_ZN32CTaskComplexAttractorPartnerWaitD1Ev",
        "_ZN32CTaskComplexAttractorPartnerWaitD2Ev",
        "_ZN23CTaskComplexAvoidEntityD0Ev",
        "_ZN23CTaskComplexAvoidEntityD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 16; k < 24; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_3,
        "_ZN23CTaskComplexAvoidEntityD2Ev",
        "_ZN39CTaskComplexAvoidOtherPedWhileWanderingD0Ev",
        "_ZN39CTaskComplexAvoidOtherPedWhileWanderingD1Ev",
        "_ZN39CTaskComplexAvoidOtherPedWhileWanderingD2Ev",
        "_ZN17CTaskComplexBeCopD0Ev",
        "_ZN19CTaskComplexBeStillD0Ev",
        "_ZN20CTaskComplexCarDriveD0Ev",
        "_ZN20CTaskComplexCarDriveD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 24; k < 32; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_4,
        "_ZN20CTaskComplexCarDriveD2Ev",
        "_ZN27CTaskComplexCarDriveMissionD0Ev",
        "_ZN27CTaskComplexCarDriveMissionD1Ev",
        "_ZN27CTaskComplexCarDriveMissionD2Ev",
        "_ZN36CTaskComplexCarDriveMissionFleeSceneD0Ev",
        "_ZN34CTaskComplexCarDriveMissionKillPedD0Ev",
        "_ZN26CTaskComplexCarDriveWanderD0Ev",
        "_ZN26CTaskComplexCarDriveWanderD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 32; k < 40; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_5,
        "_ZN26CTaskComplexCarDriveWanderD2Ev",
        "_ZN31CTaskComplexCarSlowBeDraggedOutD0Ev",
        "_ZN31CTaskComplexCarSlowBeDraggedOutD1Ev",
        "_ZN31CTaskComplexCarSlowBeDraggedOutD2Ev",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpD0Ev",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpD1Ev",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpD2Ev",
        "_ZN16CTaskComplexChatD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 40; k < 48; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_6,
        "_ZN16CTaskComplexChatD1Ev",
        "_ZN16CTaskComplexChatD2Ev",
        "_ZN17CTaskComplexClimbD0Ev",
        "_ZN20CTaskComplexCopInCarD0Ev",
        "_ZN20CTaskComplexCopInCarD1Ev",
        "_ZN20CTaskComplexCopInCarD2Ev",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingD0Ev",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 48; k < 56; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_7,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingD2Ev",
        "_ZN22CTaskComplexDestroyCarD0Ev",
        "_ZN22CTaskComplexDestroyCarD1Ev",
        "_ZN22CTaskComplexDestroyCarD2Ev",
        "_ZN27CTaskComplexDestroyCarArmedD0Ev",
        "_ZN27CTaskComplexDestroyCarArmedD1Ev",
        "_ZN27CTaskComplexDestroyCarArmedD2Ev",
        "_ZN27CTaskComplexDestroyCarMeleeD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 56; k < 64; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_8,
        "_ZN27CTaskComplexDestroyCarMeleeD1Ev",
        "_ZN27CTaskComplexDestroyCarMeleeD2Ev",
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUpD0Ev",
        "_ZN26CTaskComplexDragPedFromCarD0Ev",
        "_ZN26CTaskComplexDragPedFromCarD1Ev",
        "_ZN26CTaskComplexDragPedFromCarD2Ev",
        "_ZN26CTaskComplexDriveFireTruckD0Ev",
        "_ZN26CTaskComplexDriveFireTruckD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 64; k < 72; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_9,
        "_ZN26CTaskComplexDriveFireTruckD2Ev",
        "_ZN27CTaskComplexDrivePointRouteD0Ev",
        "_ZN27CTaskComplexDrivePointRouteD1Ev",
        "_ZN27CTaskComplexDrivePointRouteD2Ev",
        "_ZN24CTaskComplexDriveToPointD0Ev",
        "_ZN24CTaskComplexDriveToPointD1Ev",
        "_ZN24CTaskComplexDriveToPointD2Ev",
        "_ZN29CTaskComplexEnterBoatAsDriverD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 72; k < 80; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_10,
        "_ZN29CTaskComplexEnterBoatAsDriverD1Ev",
        "_ZN29CTaskComplexEnterBoatAsDriverD2Ev",
        "_ZN20CTaskComplexEnterCarD1Ev",
        "_ZN20CTaskComplexEnterCarD2Ev",
        "_ZN33CTaskComplexEnterCarAsDriverTimedD0Ev",
        "_ZN33CTaskComplexEnterCarAsDriverTimedD1Ev",
        "_ZN33CTaskComplexEnterCarAsDriverTimedD2Ev",
        "_ZN36CTaskComplexEnterCarAsPassengerTimedD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 80; k < 88; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_11,
        "_ZN36CTaskComplexEnterCarAsPassengerTimedD1Ev",
        "_ZN36CTaskComplexEnterCarAsPassengerTimedD2Ev",
        "_ZN35CTaskComplexEnterCarAsPassengerWaitD0Ev",
        "_ZN35CTaskComplexEnterCarAsPassengerWaitD1Ev",
        "_ZN35CTaskComplexEnterCarAsPassengerWaitD2Ev",
        "_ZN24CTaskComplexEvasiveCowerD0Ev",
        "_ZN24CTaskComplexEvasiveCowerD1Ev",
        "_ZN24CTaskComplexEvasiveCowerD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 88; k < 96; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_12,
        "_ZN31CTaskComplexEvasiveDiveAndGetUpD0Ev",
        "_ZN31CTaskComplexEvasiveDiveAndGetUpD1Ev",
        "_ZN31CTaskComplexEvasiveDiveAndGetUpD2Ev",
        "_ZN23CTaskComplexEvasiveStepD0Ev",
        "_ZN23CTaskComplexEvasiveStepD1Ev",
        "_ZN23CTaskComplexEvasiveStepD2Ev",
        "_ZN32CTaskComplexExtinguishFireOnFootD0Ev",
        "_ZN32CTaskComplexExtinguishFireOnFootD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 96; k < 104; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_13,
        "_ZN32CTaskComplexExtinguishFireOnFootD2Ev",
        "_ZN27CTaskComplexExtinguishFiresD0Ev",
        "_ZN18CTaskComplexFacialD0Ev",
        "_ZN18CTaskComplexFacialD1Ev",
        "_ZN18CTaskComplexFacialD2Ev",
        "_ZN24CTaskComplexFleeAnyMeansD0Ev",
        "_ZN24CTaskComplexFleeAnyMeansD1Ev",
        "_ZN24CTaskComplexFleeAnyMeansD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 104; k < 112; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_14,
        "_ZN22CTaskComplexFleeEntityD0Ev",
        "_ZN22CTaskComplexFleeEntityD1Ev",
        "_ZN22CTaskComplexFleeEntityD2Ev",
        "_ZN21CTaskComplexFleePointD0Ev",
        "_ZN21CTaskComplexFleePointD1Ev",
        "_ZN21CTaskComplexFleePointD2Ev",
        "_ZN24CTaskComplexFleeShootingD0Ev",
        "_ZN24CTaskComplexFleeShootingD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 112; k < 120; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_15,
        "_ZN24CTaskComplexFleeShootingD2Ev",
        "_ZN32CTaskComplexFollowLeaderAnyMeansD0Ev",
        "_ZN32CTaskComplexFollowLeaderAnyMeansD1Ev",
        "_ZN32CTaskComplexFollowLeaderAnyMeansD2Ev",
        "_ZN35CTaskComplexFollowLeaderInFormationD0Ev",
        "_ZN35CTaskComplexFollowLeaderInFormationD1Ev",
        "_ZN35CTaskComplexFollowLeaderInFormationD2Ev",
        "_ZN27CTaskComplexFollowNodeRouteD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 120; k < 128; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_16,
        "_ZN27CTaskComplexFollowNodeRouteD1Ev",
        "_ZN27CTaskComplexFollowNodeRouteD2Ev",
        "_ZN35CTaskComplexFollowNodeRouteShootingD0Ev",
        "_ZN35CTaskComplexFollowNodeRouteShootingD2Ev",
        "_ZN29CTaskComplexFollowPatrolRouteD0Ev",
        "_ZN29CTaskComplexFollowPatrolRouteD1Ev",
        "_ZN29CTaskComplexFollowPatrolRouteD2Ev",
        "_ZN30CTaskComplexFollowPedFootstepsD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 128; k < 136; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_17,
        "_ZN30CTaskComplexFollowPedFootstepsD1Ev",
        "_ZN30CTaskComplexFollowPedFootstepsD2Ev",
        "_ZN28CTaskComplexFollowPointRouteD0Ev",
        "_ZN28CTaskComplexFollowPointRouteD1Ev",
        "_ZN28CTaskComplexFollowPointRouteD2Ev",
        "_ZN24CTaskComplexGangFollowerD0Ev",
        "_ZN24CTaskComplexGangFollowerD1Ev",
        "_ZN24CTaskComplexGangFollowerD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 136; k < 144; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_18,
        "_ZN27CTaskComplexGangJoinRespondD0Ev",
        "_ZN27CTaskComplexGangJoinRespondD1Ev",
        "_ZN27CTaskComplexGangJoinRespondD2Ev",
        "_ZN22CTaskComplexGangLeaderD0Ev",
        "_ZN22CTaskComplexGangLeaderD1Ev",
        "_ZN22CTaskComplexGangLeaderD2Ev",
        "_ZN25CTaskComplexGetOnBoatSeatD0Ev",
        "_ZN25CTaskComplexGetOnBoatSeatD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 144; k < 152; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_19,
        "_ZN25CTaskComplexGetOnBoatSeatD2Ev",
        "_ZN26CTaskComplexGoPickUpEntityD0Ev",
        "_ZN26CTaskComplexGoPickUpEntityD1Ev",
        "_ZN26CTaskComplexGoPickUpEntityD2Ev",
        "_ZN25CTaskComplexGoToAttractorD0Ev",
        "_ZN25CTaskComplexGoToAttractorD1Ev",
        "_ZN25CTaskComplexGoToAttractorD2Ev",
        "_ZN33CTaskComplexGoToBoatSteeringWheelD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 152; k < 160; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_20,
        "_ZN33CTaskComplexGoToBoatSteeringWheelD1Ev",
        "_ZN33CTaskComplexGoToBoatSteeringWheelD2Ev",
        "_ZN36CTaskComplexGoToCarDoorAndStandStillD0Ev",
        "_ZN36CTaskComplexGoToCarDoorAndStandStillD1Ev",
        "_ZN36CTaskComplexGoToCarDoorAndStandStillD2Ev",
        "_ZN27CTaskComplexGoToPointAimingD0Ev",
        "_ZN27CTaskComplexGoToPointAimingD1Ev",
        "_ZN27CTaskComplexGoToPointAimingD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 160; k < 168; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_21,
        "_ZN34CTaskComplexGoToPointAndStandStillD0Ev",
        "_ZN34CTaskComplexGoToPointAndStandStillD1Ev",
        "_ZN34CTaskComplexGoToPointAndStandStillD2Ev",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingD0Ev",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingD1Ev",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingD2Ev",
        "_ZN39CTaskComplexGoToPointAndStandStillTimedD0Ev",
        "_ZN39CTaskComplexGoToPointAndStandStillTimedD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 168; k < 176; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_22,
        "_ZN39CTaskComplexGoToPointAndStandStillTimedD2Ev",
        "_ZN29CTaskComplexGoToPointAnyMeansD0Ev",
        "_ZN29CTaskComplexGoToPointAnyMeansD1Ev",
        "_ZN29CTaskComplexGoToPointAnyMeansD2Ev",
        "_ZN29CTaskComplexGoToPointShootingD0Ev",
        "_ZN48CTaskComplexGoToPointUntilCollisionAndStandStillD0Ev",
        "_ZN28CTaskComplexHitByGunResponseD0Ev",
        "_ZN25CTaskComplexHitPedWithCarD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 176; k < 184; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_23,
        "_ZN25CTaskComplexHitPedWithCarD1Ev",
        "_ZN25CTaskComplexHitPedWithCarD2Ev",
        "_ZN23CTaskComplexHitResponseD0Ev",
        "_ZN30CTaskComplexInvestigateDeadPedD0Ev",
        "_ZN30CTaskComplexInvestigateDeadPedD1Ev",
        "_ZN30CTaskComplexInvestigateDeadPedD2Ev",
        "_ZN34CTaskComplexInvestigateDisturbanceD0Ev",
        "_ZN34CTaskComplexInvestigateDisturbanceD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 184; k < 192; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_24,
        "_ZN34CTaskComplexInvestigateDisturbanceD2Ev",
        "_ZN26CTaskComplexKillAllThreatsD0Ev",
        "_ZN26CTaskComplexKillAllThreatsD1Ev",
        "_ZN26CTaskComplexKillAllThreatsD2Ev",
        "_ZN24CTaskComplexKillCriminalD0Ev",
        "_ZN24CTaskComplexKillCriminalD1Ev",
        "_ZN24CTaskComplexKillCriminalD2Ev",
        "_ZN27CTaskComplexKillPedFromBoatD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 192; k < 200; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_25,
        "_ZN27CTaskComplexKillPedFromBoatD1Ev",
        "_ZN27CTaskComplexKillPedFromBoatD2Ev",
        "_ZN30CTaskComplexKillPedGroupOnFootD0Ev",
        "_ZN30CTaskComplexKillPedGroupOnFootD1Ev",
        "_ZN30CTaskComplexKillPedGroupOnFootD2Ev",
        "_ZN25CTaskComplexKillPedOnFootD0Ev",
        "_ZN25CTaskComplexKillPedOnFootD1Ev",
        "_ZN25CTaskComplexKillPedOnFootD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 200; k < 208; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_26,
        "_ZN30CTaskComplexKillPedOnFootArmedD0Ev",
        "_ZN30CTaskComplexKillPedOnFootArmedD1Ev",
        "_ZN30CTaskComplexKillPedOnFootArmedD2Ev",
        "_ZN30CTaskComplexKillPedOnFootMeleeD0Ev",
        "_ZN30CTaskComplexKillPedOnFootMeleeD1Ev",
        "_ZN30CTaskComplexKillPedOnFootMeleeD2Ev",
        "_ZN32CTaskComplexKillPedOnFootStealthD0Ev",
        "_ZN32CTaskComplexKillPedOnFootStealthD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 208; k < 216; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_27,
        "_ZN32CTaskComplexKillPedOnFootStealthD2Ev",
        "_ZN23CTaskComplexLeaveAnyCarD0Ev",
        "_ZN21CTaskComplexLeaveBoatD0Ev",
        "_ZN21CTaskComplexLeaveBoatD1Ev",
        "_ZN21CTaskComplexLeaveBoatD2Ev",
        "_ZN20CTaskComplexLeaveCarD0Ev",
        "_ZN20CTaskComplexLeaveCarD1Ev",
        "_ZN20CTaskComplexLeaveCarD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 216; k < 224; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_28,
        "_ZN26CTaskComplexLeaveCarAndDieD0Ev",
        "_ZN27CTaskComplexLeaveCarAndFleeD0Ev",
        "_ZN27CTaskComplexLeaveCarAndFleeD1Ev",
        "_ZN27CTaskComplexLeaveCarAndFleeD2Ev",
        "_ZN29CTaskComplexLeaveCarAndWanderD0Ev",
        "_ZN29CTaskComplexLeaveCarAndWanderD1Ev",
        "_ZN29CTaskComplexLeaveCarAndWanderD2Ev",
        "_ZN35CTaskComplexLeaveCarAsPassengerWaitD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 224; k < 232; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_29,
        "_ZN35CTaskComplexLeaveCarAsPassengerWaitD1Ev",
        "_ZN35CTaskComplexLeaveCarAsPassengerWaitD2Ev",
        "_ZN32CTaskComplexMedicTreatInjuredPedD0Ev",
        "_ZN32CTaskComplexMedicTreatInjuredPedD1Ev",
        "_ZN32CTaskComplexMedicTreatInjuredPedD2Ev",
        "_ZN27CTaskComplexMoveBackAndJumpD0Ev",
        "_ZN19CTaskComplexPartnerD1Ev",
        "_ZN19CTaskComplexPartnerD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 232; k < 240; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_30,
        "_ZN23CTaskComplexPartnerChatD0Ev",
        "_ZN23CTaskComplexPartnerChatD1Ev",
        "_ZN23CTaskComplexPartnerChatD2Ev",
        "_ZN25CTaskComplexPolicePursuitD0Ev",
        "_ZN25CTaskComplexPolicePursuitD1Ev",
        "_ZN25CTaskComplexPolicePursuitD2Ev",
        "_ZN26CTaskComplexPresentIDToCopD0Ev",
        "_ZN26CTaskComplexPresentIDToCopD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 240; k < 248; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_31,
        "_ZN26CTaskComplexPresentIDToCopD2Ev",
        "_ZN25CTaskComplexReactToAttackD0Ev",
        "_ZN25CTaskComplexReactToAttackD1Ev",
        "_ZN25CTaskComplexReactToAttackD2Ev",
        "_ZN29CTaskComplexReactToGunAimedAtD0Ev",
        "_ZN29CTaskComplexReactToGunAimedAtD1Ev",
        "_ZN29CTaskComplexReactToGunAimedAtD2Ev",
        "_ZN20CTaskComplexRoadRageD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 248; k < 256; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_32,
        "_ZN20CTaskComplexRoadRageD1Ev",
        "_ZN20CTaskComplexRoadRageD2Ev",
        "_ZN32CTaskComplexScreamInCarThenLeaveD0Ev",
        "_ZN32CTaskComplexScreamInCarThenLeaveD1Ev",
        "_ZN32CTaskComplexScreamInCarThenLeaveD2Ev",
        "_ZN36CTaskComplexSeekCoverUntilTargetDeadD0Ev",
        "_ZN36CTaskComplexSeekCoverUntilTargetDeadD1Ev",
        "_ZN36CTaskComplexSeekCoverUntilTargetDeadD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 256; k < 264; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_33,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorED0Ev",
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorED2Ev",
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingED0Ev",
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingED2Ev",
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceED0Ev",
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceED2Ev",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosED0Ev",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosED2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 264; k < 272; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_34,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetED0Ev",
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetED2Ev",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardED0Ev",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardED2Ev",
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdED0Ev",
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdED2Ev",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetED0Ev",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetED2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 272; k < 280; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_35,
        "_ZN28CTaskComplexSeekEntityAimingD0Ev",
        "_ZN28CTaskComplexSeekEntityAimingD1Ev",
        "_ZN28CTaskComplexSeekEntityAimingD2Ev",
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetED0Ev",
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetED2Ev",
        "_ZN20CTaskComplexSequenceD0Ev",
        "_ZN24CTaskComplexShuffleSeatsD0Ev",
        "_ZN24CTaskComplexShuffleSeatsD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 280; k < 288; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_36,
        "_ZN24CTaskComplexShuffleSeatsD2Ev",
        "_ZN23CTaskComplexSignalAtPedD0Ev",
        "_ZN23CTaskComplexSignalAtPedD1Ev",
        "_ZN23CTaskComplexSignalAtPedD2Ev",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUpD0Ev",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUpD1Ev",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUpD2Ev",
        "_ZN27CTaskComplexSmartFleeEntityD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 288; k < 296; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_37,
        "_ZN27CTaskComplexSmartFleeEntityD1Ev",
        "_ZN27CTaskComplexSmartFleeEntityD2Ev",
        "_ZN26CTaskComplexSmartFleePointD0Ev",
        "_ZN26CTaskComplexSmartFleePointD1Ev",
        "_ZN26CTaskComplexSmartFleePointD2Ev",
        "_ZN22CTaskComplexStareAtPedD0Ev",
        "_ZN22CTaskComplexStareAtPedD1Ev",
        "_ZN22CTaskComplexStareAtPedD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 296; k < 304; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_38,
        "_ZN20CTaskComplexStealCarD0Ev",
        "_ZN20CTaskComplexStealCarD1Ev",
        "_ZN20CTaskComplexStealCarD2Ev",
        "_ZN22CTaskComplexStuckInAirD0Ev",
        "_ZN20CTaskComplexSunbatheD0Ev",
        "_ZN20CTaskComplexSunbatheD1Ev",
        "_ZN20CTaskComplexSunbatheD2Ev",
        "_ZN23CTaskComplexTrackEntityD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 304; k < 312; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_39,
        "_ZN23CTaskComplexTrackEntityD1Ev",
        "_ZN23CTaskComplexTrackEntityD2Ev",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoordD0Ev",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoordD1Ev",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoordD2Ev",
        "_ZN24CTaskComplexUseAttractorD0Ev",
        "_ZN24CTaskComplexUseAttractorD1Ev",
        "_ZN24CTaskComplexUseAttractorD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 312; k < 320; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_40,
        "_ZN31CTaskComplexUseAttractorPartnerD0Ev",
        "_ZN31CTaskComplexUseAttractorPartnerD1Ev",
        "_ZN31CTaskComplexUseAttractorPartnerD2Ev",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractorD0Ev",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractorD1Ev",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractorD2Ev",
        "_ZN46CTaskComplexUseClosestFreeScriptedAttractorRunD0Ev",
        "_ZN49CTaskComplexUseClosestFreeScriptedAttractorSprintD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 320; k < 328; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_41,
        "_ZN21CTaskComplexUseEffectD0Ev",
        "_ZN21CTaskComplexUseEffectD1Ev",
        "_ZN21CTaskComplexUseEffectD2Ev",
        "_ZN28CTaskComplexUseEffectRunningD0Ev",
        "_ZN30CTaskComplexUseEffectSprintingD0Ev",
        "_ZN24CTaskComplexUseEntryExitD0Ev",
        "_ZN22CTaskComplexUseGogglesD0Ev",
        "_ZN26CTaskComplexUseMobilePhoneD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 328; k < 336; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_42,
        "_ZN26CTaskComplexUseMobilePhoneD1Ev",
        "_ZN26CTaskComplexUseMobilePhoneD2Ev",
        "_ZN30CTaskComplexUsePairedAttractorD0Ev",
        "_ZN30CTaskComplexUsePairedAttractorD1Ev",
        "_ZN30CTaskComplexUsePairedAttractorD2Ev",
        "_ZN32CTaskComplexUseScriptedAttractorD0Ev",
        "_ZN32CTaskComplexUseScriptedAttractorD1Ev",
        "_ZN32CTaskComplexUseScriptedAttractorD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 336; k < 344; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_43,
        "_ZN28CTaskComplexUseScriptedBrainD0Ev",
        "_ZN28CTaskComplexUseScriptedBrainD1Ev",
        "_ZN28CTaskComplexUseScriptedBrainD2Ev",
        "_ZN23CTaskComplexUseSequenceD0Ev",
        "_ZN23CTaskComplexUseSequenceD1Ev",
        "_ZN23CTaskComplexUseSequenceD2Ev",
        "_ZN23CTaskComplexUseSwatRopeD0Ev",
        "_ZN23CTaskComplexUseSwatRopeD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 344; k < 352; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_44,
        "_ZN23CTaskComplexUseSwatRopeD2Ev",
        "_ZN26CTaskComplexUseWaterCannonD0Ev",
        "_ZN26CTaskComplexUseWaterCannonD1Ev",
        "_ZN26CTaskComplexUseWaterCannonD2Ev",
        "_ZN27CTaskComplexWaitAtAttractorD0Ev",
        "_ZN27CTaskComplexWaitAtAttractorD1Ev",
        "_ZN27CTaskComplexWaitAtAttractorD2Ev",
        "_ZN25CTaskComplexWaitForBackupD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 352; k < 360; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_45,
        "_ZN25CTaskComplexWaitForBackupD1Ev",
        "_ZN25CTaskComplexWaitForBackupD2Ev",
        "_ZN22CTaskComplexWaitForBusD0Ev",
        "_ZN29CTaskComplexWaitForDryWeatherD0Ev",
        "_ZN28CTaskComplexWalkAlongsidePedD0Ev",
        "_ZN28CTaskComplexWalkAlongsidePedD1Ev",
        "_ZN28CTaskComplexWalkAlongsidePedD2Ev",
        "_ZN36CTaskComplexWalkRoundBuildingAttemptD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 360; k < 368; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_46,
        "_ZN36CTaskComplexWalkRoundBuildingAttemptD1Ev",
        "_ZN36CTaskComplexWalkRoundBuildingAttemptD2Ev",
        "_ZN24CTaskComplexWalkRoundCarD0Ev",
        "_ZN24CTaskComplexWalkRoundCarD1Ev",
        "_ZN24CTaskComplexWalkRoundCarD2Ev",
        "_ZN27CTaskComplexWalkRoundObjectD0Ev",
        "_ZN27CTaskComplexWalkRoundObjectD1Ev",
        "_ZN27CTaskComplexWalkRoundObjectD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 368; k < 376; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_47,
        "_ZN18CTaskComplexWanderD1Ev",
        "_ZN18CTaskComplexWanderD2Ev",
        "_ZN21CTaskComplexWanderCopD0Ev",
        "_ZN21CTaskComplexWanderCopD2Ev",
        "_ZN26CTaskComplexWanderCriminalD0Ev",
        "_ZN22CTaskComplexWanderFleeD0Ev",
        "_ZN22CTaskComplexWanderFleeD1Ev",
        "_ZN22CTaskComplexWanderFleeD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 376; k < 384; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_48,
        "_ZN22CTaskComplexWanderGangD0Ev",
        "_ZN23CTaskComplexWanderMedicD0Ev",
        "_ZN28CTaskComplexWanderProstituteD0Ev",
        "_ZN26CTaskComplexWanderStandardD0Ev",
        "_ZN18CTaskGangHasslePedD0Ev",
        "_ZN18CTaskGangHasslePedD1Ev",
        "_ZN18CTaskGangHasslePedD2Ev",
        "_ZN22CTaskGangHassleVehicleD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 384; k < 392; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_49,
        "_ZN22CTaskGangHassleVehicleD1Ev",
        "_ZN22CTaskGangHassleVehicleD2Ev",
        "_ZN23CTaskGoToVehicleAndLeanD0Ev",
        "_ZN23CTaskGoToVehicleAndLeanD1Ev",
        "_ZN23CTaskGoToVehicleAndLeanD2Ev",
        "_ZN22CTaskInteriorBeInHouseD0Ev",
        "_ZN22CTaskInteriorBeInHouseD1Ev",
        "_ZN22CTaskInteriorBeInHouseD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 392; k < 400; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_50,
        "_ZN21CTaskInteriorBeInShopD0Ev",
        "_ZN21CTaskInteriorBeInShopD1Ev",
        "_ZN21CTaskInteriorBeInShopD2Ev",
        "_ZN21CTaskInteriorGoToInfoD0Ev",
        "_ZN21CTaskInteriorGoToInfoD1Ev",
        "_ZN21CTaskInteriorGoToInfoD2Ev",
        "_ZN21CTaskInteriorLieInBedD0Ev",
        "_ZN21CTaskInteriorLieInBedD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 400; k < 408; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_51,
        "_ZN21CTaskInteriorLieInBedD2Ev",
        "_ZN22CTaskInteriorSitAtDeskD0Ev",
        "_ZN22CTaskInteriorSitAtDeskD1Ev",
        "_ZN22CTaskInteriorSitAtDeskD2Ev",
        "_ZN23CTaskInteriorSitInChairD0Ev",
        "_ZN23CTaskInteriorSitInChairD1Ev",
        "_ZN23CTaskInteriorSitInChairD2Ev",
        "_ZN18CTaskLeanOnVehicleD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 408; k < 416; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_52,
        "_ZN18CTaskLeanOnVehicleD1Ev",
        "_ZN18CTaskLeanOnVehicleD2Ev",
        "_ZN12CTaskManagerD1Ev",
        "_ZN12CTaskManagerD2Ev",
        "_ZN17CTaskSimpleAbseilD0Ev",
        "_ZN25CTaskSimpleAchieveHeadingD0Ev",
        "_ZN25CTaskSimpleAchieveHeadingD1Ev",
        "_ZN25CTaskSimpleAchieveHeadingD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 416; k < 424; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_53,
        "_ZN35CTaskSimpleAffectSecondaryBehaviourD0Ev",
        "_ZN35CTaskSimpleAffectSecondaryBehaviourD1Ev",
        "_ZN35CTaskSimpleAffectSecondaryBehaviourD2Ev",
        "_ZN15CTaskSimpleAnimD1Ev",
        "_ZN15CTaskSimpleAnimD2Ev",
        "_ZN20CTaskSimpleArrestPedD0Ev",
        "_ZN20CTaskSimpleArrestPedD1Ev",
        "_ZN20CTaskSimpleArrestPedD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 424; k < 432; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_54,
        "_ZN16CTaskSimpleBeHitD0Ev",
        "_ZN16CTaskSimpleBeHitD1Ev",
        "_ZN16CTaskSimpleBeHitD2Ev",
        "_ZN27CTaskSimpleBeHitWhileMovingD0Ev",
        "_ZN27CTaskSimpleBeHitWhileMovingD1Ev",
        "_ZN27CTaskSimpleBeHitWhileMovingD2Ev",
        "_ZN27CTaskSimpleBeKickedOnGroundD0Ev",
        "_ZN27CTaskSimpleBeKickedOnGroundD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 432; k < 440; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_55,
        "_ZN27CTaskSimpleBeKickedOnGroundD2Ev",
        "_ZN21CTaskSimpleBikeJackedD0Ev",
        "_ZN21CTaskSimpleBikeJackedD1Ev",
        "_ZN21CTaskSimpleBikeJackedD2Ev",
        "_ZN19CTaskSimpleCarAlignD0Ev",
        "_ZN19CTaskSimpleCarAlignD1Ev",
        "_ZN19CTaskSimpleCarAlignD2Ev",
        "_ZN33CTaskSimpleCarCloseDoorFromInsideD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 440; k < 448; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_56,
        "_ZN33CTaskSimpleCarCloseDoorFromInsideD1Ev",
        "_ZN33CTaskSimpleCarCloseDoorFromInsideD2Ev",
        "_ZN34CTaskSimpleCarCloseDoorFromOutsideD0Ev",
        "_ZN34CTaskSimpleCarCloseDoorFromOutsideD1Ev",
        "_ZN34CTaskSimpleCarCloseDoorFromOutsideD2Ev",
        "_ZN19CTaskSimpleCarDriveD0Ev",
        "_ZN19CTaskSimpleCarDriveD1Ev",
        "_ZN19CTaskSimpleCarDriveD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 448; k < 456; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_57,
        "_ZN24CTaskSimpleCarDriveTimedD0Ev",
        "_ZN21CTaskSimpleCarFallOutD0Ev",
        "_ZN21CTaskSimpleCarFallOutD1Ev",
        "_ZN21CTaskSimpleCarFallOutD2Ev",
        "_ZN25CTaskSimpleCarForcePedOutD0Ev",
        "_ZN25CTaskSimpleCarForcePedOutD1Ev",
        "_ZN25CTaskSimpleCarForcePedOutD2Ev",
        "_ZN19CTaskSimpleCarGetInD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 456; k < 464; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_58,
        "_ZN19CTaskSimpleCarGetInD1Ev",
        "_ZN19CTaskSimpleCarGetInD2Ev",
        "_ZN20CTaskSimpleCarGetOutD0Ev",
        "_ZN20CTaskSimpleCarGetOutD1Ev",
        "_ZN20CTaskSimpleCarGetOutD2Ev",
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseD0Ev",
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseD1Ev",
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 464; k < 472; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_59,
        "_ZN21CTaskSimpleCarJumpOutD0Ev",
        "_ZN21CTaskSimpleCarJumpOutD1Ev",
        "_ZN21CTaskSimpleCarJumpOutD2Ev",
        "_ZN33CTaskSimpleCarOpenDoorFromOutsideD0Ev",
        "_ZN33CTaskSimpleCarOpenDoorFromOutsideD1Ev",
        "_ZN33CTaskSimpleCarOpenDoorFromOutsideD2Ev",
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideD0Ev",
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 472; k < 480; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_60,
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideD2Ev",
        "_ZN30CTaskSimpleCarSetPedInAsDriverD0Ev",
        "_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev",
        "_ZN30CTaskSimpleCarSetPedInAsDriverD2Ev",
        "_ZN33CTaskSimpleCarSetPedInAsPassengerD0Ev",
        "_ZN33CTaskSimpleCarSetPedInAsPassengerD1Ev",
        "_ZN33CTaskSimpleCarSetPedInAsPassengerD2Ev",
        "_ZN23CTaskSimpleCarSetPedOutD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 480; k < 488; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_61,
        "_ZN23CTaskSimpleCarSetPedOutD1Ev",
        "_ZN23CTaskSimpleCarSetPedOutD2Ev",
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOutD0Ev",
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOutD1Ev",
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOutD2Ev",
        "_ZN27CTaskSimpleCarSetTempActionD0Ev",
        "_ZN27CTaskSimpleCarSetTempActionD1Ev",
        "_ZN27CTaskSimpleCarSetTempActionD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 488; k < 496; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_62,
        "_ZN21CTaskSimpleCarShuffleD0Ev",
        "_ZN21CTaskSimpleCarShuffleD1Ev",
        "_ZN21CTaskSimpleCarShuffleD2Ev",
        "_ZN30CTaskSimpleCarSlowBeDraggedOutD0Ev",
        "_ZN30CTaskSimpleCarSlowBeDraggedOutD1Ev",
        "_ZN30CTaskSimpleCarSlowBeDraggedOutD2Ev",
        "_ZN28CTaskSimpleCarSlowDragPedOutD0Ev",
        "_ZN28CTaskSimpleCarSlowDragPedOutD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 496; k < 504; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_63,
        "_ZN28CTaskSimpleCarSlowDragPedOutD2Ev",
        "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseD0Ev",
        "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseD1Ev",
        "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseD2Ev",
        "_ZN28CTaskSimpleCarWaitToSlowDownD0Ev",
        "_ZN28CTaskSimpleCarWaitToSlowDownD1Ev",
        "_ZN28CTaskSimpleCarWaitToSlowDownD2Ev",
        "_ZN15CTaskSimpleChatD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 504; k < 512; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_64,
        "_ZN18CTaskSimpleChokingD0Ev",
        "_ZN18CTaskSimpleChokingD1Ev",
        "_ZN18CTaskSimpleChokingD2Ev",
        "_ZN22CTaskSimpleClearLookAtD0Ev",
        "_ZN16CTaskSimpleClimbD0Ev",
        "_ZN16CTaskSimpleClimbD1Ev",
        "_ZN16CTaskSimpleClimbD2Ev",
        "_ZN16CTaskSimpleCowerD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 512; k < 520; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_65,
        "_ZN28CTaskSimpleCreateCarAndGetInD0Ev",
        "_ZN28CTaskSimpleCreateCarAndGetInD1Ev",
        "_ZN28CTaskSimpleCreateCarAndGetInD2Ev",
        "_ZN15CTaskSimpleDeadD0Ev",
        "_ZN19CTaskSimpleDetonateD0Ev",
        "_ZN16CTaskSimpleDrownD0Ev",
        "_ZN16CTaskSimpleDrownD1Ev",
        "_ZN16CTaskSimpleDrownD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 520; k < 528; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_66,
        "_ZN21CTaskSimpleDrownInCarD0Ev",
        "_ZN15CTaskSimpleDuckD0Ev",
        "_ZN15CTaskSimpleDuckD1Ev",
        "_ZN15CTaskSimpleDuckD2Ev",
        "_ZN33CTaskSimpleDuckWhileShotsWhizzingD0Ev",
        "_ZN33CTaskSimpleDuckWhileShotsWhizzingD1Ev",
        "_ZN33CTaskSimpleDuckWhileShotsWhizzingD2Ev",
        "_ZN22CTaskSimpleEvasiveDiveD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 528; k < 536; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_67,
        "_ZN22CTaskSimpleEvasiveDiveD1Ev",
        "_ZN22CTaskSimpleEvasiveDiveD2Ev",
        "_ZN22CTaskSimpleEvasiveStepD0Ev",
        "_ZN22CTaskSimpleEvasiveStepD1Ev",
        "_ZN22CTaskSimpleEvasiveStepD2Ev",
        "_ZN17CTaskSimpleFacialD0Ev",
        "_ZN17CTaskSimpleFacialD1Ev",
        "_ZN17CTaskSimpleFacialD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 536; k < 544; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_68,
        "_ZN16CTaskSimpleFightD0Ev",
        "_ZN16CTaskSimpleFightD1Ev",
        "_ZN16CTaskSimpleFightD2Ev",
        "_ZN26CTaskSimpleFightingControlD0Ev",
        "_ZN26CTaskSimpleFightingControlD1Ev",
        "_ZN26CTaskSimpleFightingControlD2Ev",
        "_ZN22CTaskSimpleFinishBrainD0Ev",
        "_ZN22CTaskSimpleGangDriveByD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 544; k < 552; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_69,
        "_ZN22CTaskSimpleGangDriveByD1Ev",
        "_ZN22CTaskSimpleGangDriveByD2Ev",
        "_ZN15CTaskSimpleGoToD1Ev",
        "_ZN15CTaskSimpleGoToD2Ev",
        "_ZN20CTaskSimpleGoToPointD0Ev",
        "_ZN20CTaskSimpleGoToPointD1Ev",
        "_ZN20CTaskSimpleGoToPointD2Ev",
        "_ZN24CTaskSimpleGoToPointFineD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 552; k < 560; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_70,
        "_ZN24CTaskSimpleGoToPointFineD1Ev",
        "_ZN24CTaskSimpleGoToPointFineD2Ev",
        "_ZN21CTaskSimpleGunControlD0Ev",
        "_ZN21CTaskSimpleGunControlD1Ev",
        "_ZN21CTaskSimpleGunControlD2Ev",
        "_ZN19CTaskSimpleHailTaxiD0Ev",
        "_ZN27CTaskSimpleHailTaxiAndPauseD0Ev",
        "_ZN18CTaskSimpleHandsUpD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 560; k < 568; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_71,
        "_ZN28CTaskSimpleHitByGunFromFrontD0Ev",
        "_ZN27CTaskSimpleHitByGunFromLeftD0Ev",
        "_ZN27CTaskSimpleHitByGunFromRearD0Ev",
        "_ZN28CTaskSimpleHitByGunFromRightD0Ev",
        "_ZN22CTaskSimpleHitFromBackD0Ev",
        "_ZN24CTaskSimpleHitFromBehindD0Ev",
        "_ZN23CTaskSimpleHitFromFrontD0Ev",
        "_ZN22CTaskSimpleHitFromLeftD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 568; k < 576; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_72,
        "_ZN23CTaskSimpleHitFromRightD0Ev",
        "_ZN18CTaskSimpleHitHeadD0Ev",
        "_ZN18CTaskSimpleHitHeadD1Ev",
        "_ZN18CTaskSimpleHitHeadD2Ev",
        "_ZN18CTaskSimpleHitWallD0Ev",
        "_ZN21CTaskSimpleHoldEntityD0Ev",
        "_ZN21CTaskSimpleHoldEntityD1Ev",
        "_ZN21CTaskSimpleHoldEntityD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 576; k < 584; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_73,
        "_ZN25CTaskSimpleHurtPedWithCarD0Ev",
        "_ZN25CTaskSimpleHurtPedWithCarD1Ev",
        "_ZN25CTaskSimpleHurtPedWithCarD2Ev",
        "_ZN18CTaskSimpleIKChainD0Ev",
        "_ZN18CTaskSimpleIKChainD1Ev",
        "_ZN18CTaskSimpleIKChainD2Ev",
        "_ZN19CTaskSimpleIKLookAtD0Ev",
        "_ZN19CTaskSimpleIKLookAtD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 584; k < 592; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_74,
        "_ZN19CTaskSimpleIKLookAtD2Ev",
        "_ZN20CTaskSimpleIKManagerD0Ev",
        "_ZN20CTaskSimpleIKManagerD1Ev",
        "_ZN20CTaskSimpleIKManagerD2Ev",
        "_ZN21CTaskSimpleIKPointArmD0Ev",
        "_ZN21CTaskSimpleIKPointArmD1Ev",
        "_ZN21CTaskSimpleIKPointArmD2Ev",
        "_ZN16CTaskSimpleInAirD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 592; k < 600; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_75,
        "_ZN16CTaskSimpleInAirD1Ev",
        "_ZN16CTaskSimpleInAirD2Ev",
        "_ZN18CTaskSimpleJetPackD0Ev",
        "_ZN18CTaskSimpleJetPackD1Ev",
        "_ZN18CTaskSimpleJetPackD2Ev",
        "_ZN15CTaskSimpleJumpD0Ev",
        "_ZN15CTaskSimpleJumpD1Ev",
        "_ZN15CTaskSimpleJumpD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 600; k < 608; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_76,
        "_ZN25CTaskSimpleKillPedWithCarD0Ev",
        "_ZN25CTaskSimpleKillPedWithCarD1Ev",
        "_ZN25CTaskSimpleKillPedWithCarD2Ev",
        "_ZN20CTaskSimpleLookAboutD0Ev",
        "_ZN15CTaskSimpleNoneD0Ev",
        "_ZN22CTaskSimpleOnEscalatorD0Ev",
        "_ZN16CTaskSimplePauseD0Ev",
        "_ZN21CTaskSimplePickUpBikeD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 608; k < 616; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_77,
        "_ZN21CTaskSimplePickUpBikeD1Ev",
        "_ZN21CTaskSimplePickUpBikeD2Ev",
        "_ZN23CTaskSimplePickUpEntityD0Ev",
        "_ZN29CTaskSimplePlayHandSignalAnimD0Ev",
        "_ZN29CTaskSimplePlayHandSignalAnimD1Ev",
        "_ZN29CTaskSimplePlayHandSignalAnimD2Ev",
        "_ZN23CTaskSimplePlayerOnFireD0Ev",
        "_ZN23CTaskSimplePlayerOnFireD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 616; k < 624; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_78,
        "_ZN23CTaskSimplePlayerOnFireD2Ev",
        "_ZN24CTaskSimplePutDownEntityD0Ev",
        "_ZN18CTaskSimpleRunAnimD0Ev",
        "_ZN30CTaskSimpleRunAnimLoopedMiddleD0Ev",
        "_ZN23CTaskSimpleRunNamedAnimD0Ev",
        "_ZN23CTaskSimpleRunTimedAnimD0Ev",
        "_ZN14CTaskSimpleSayD0Ev",
        "_ZN22CTaskSimpleScratchHeadD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 624; k < 632; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_79,
        "_ZN31CTaskSimpleSetCharDecisionMakerD0Ev",
        "_ZN39CTaskSimpleSetCharIgnoreWeaponRangeFlagD0Ev",
        "_ZN34CTaskSimpleSetKindaStayInSamePlaceD0Ev",
        "_ZN29CTaskSimpleSetPedAsAutoDriverD0Ev",
        "_ZN29CTaskSimpleSetPedAsAutoDriverD1Ev",
        "_ZN29CTaskSimpleSetPedAsAutoDriverD2Ev",
        "_ZN29CTaskSimpleSetStayInSamePlaceD0Ev",
        "_ZN18CTaskSimpleSitDownD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 632; k < 640; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_80,
        "_ZN18CTaskSimpleSitDownD1Ev",
        "_ZN18CTaskSimpleSitDownD2Ev",
        "_ZN23CTaskSimpleSlideToCoordD0Ev",
        "_ZN23CTaskSimpleSlideToCoordD1Ev",
        "_ZN23CTaskSimpleSlideToCoordD2Ev",
        "_ZN18CTaskSimpleStandUpD0Ev",
        "_ZN18CTaskSimpleStandUpD1Ev",
        "_ZN18CTaskSimpleStandUpD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 640; k < 648; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_81,
        "_ZN22CTaskSimpleStealthKillD0Ev",
        "_ZN22CTaskSimpleStealthKillD1Ev",
        "_ZN22CTaskSimpleStealthKillD2Ev",
        "_ZN15CTaskSimpleSwimD0Ev",
        "_ZN15CTaskSimpleSwimD1Ev",
        "_ZN15CTaskSimpleSwimD2Ev",
        "_ZN23CTaskSimpleThrowControlD0Ev",
        "_ZN23CTaskSimpleThrowControlD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 648; k < 656; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_82,
        "_ZN23CTaskSimpleThrowControlD2Ev",
        "_ZN26CTaskSimpleThrowProjectileD0Ev",
        "_ZN26CTaskSimpleThrowProjectileD1Ev",
        "_ZN26CTaskSimpleThrowProjectileD2Ev",
        "_ZN33CTaskSimpleTogglePedThreatScannerD0Ev",
        "_ZN23CTaskSimpleTriggerEventD0Ev",
        "_ZN23CTaskSimpleTriggerEventD2Ev",
        "_ZN24CTaskSimpleTriggerLookAtD0Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 656; k < 664; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_83,
        "_ZN24CTaskSimpleTriggerLookAtD1Ev",
        "_ZN24CTaskSimpleTriggerLookAtD2Ev",
        "_ZN18CTaskSimpleTurn180D0Ev",
        "_ZN26CTaskSimpleUninterruptableD0Ev",
        "_ZN17CTaskSimpleUseAtmD0Ev",
        "_ZN17CTaskSimpleUseGunD0Ev",
        "_ZN17CTaskSimpleUseGunD1Ev",
        "_ZN17CTaskSimpleUseGunD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 664; k < 672; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_84,
        "_ZN21CTaskSimpleWaitForBusD0Ev",
        "_ZN23CTaskSimpleWaitForPizzaD0Ev",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatchD0Ev",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatchD1Ev",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatchD2Ev",
        "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatchD0Ev",
        "_ZN30CTaskSimpleWaitUntilPedIsInCarD0Ev",
        "_ZN30CTaskSimpleWaitUntilPedIsInCarD1Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 672; k < 680; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
DT_TEST(tasks_wave6, tasks_w6_dtor_85,
        "_ZN30CTaskSimpleWaitUntilPedIsInCarD2Ev",
        "_ZN31CTaskSimpleWaitUntilPedIsOutCarD0Ev",
        "_ZN31CTaskSimpleWaitUntilPedIsOutCarD1Ev",
        "_ZN31CTaskSimpleWaitUntilPedIsOutCarD2Ev") {
    Pools pools;
    if (!pools.install(c)) return;
    for (int k = 680; k < 684; ++k) runEntry(c, kEntries[k], pools);
    pools.restore();
}
