// Differential A/B wave 9: Tasks subtask lifecycle
// (CreateFirstSubTask / CreateNextSubTask / ControlSubTask /
// CreateSubTask).
//
// Why this group: at HEAD 9b07e65 the ledger has 10,087 symbols
// with no DT_TEST coverage (8,178 covered, 7,568 verified).
// RenderWare (1,713) and Library/CRT (1,479) are larger but, as
// wave 8 documented, have no coherent isolated 300+ slice
// (TU-statics never claimed, emu/RQ GL state, libpng/OpenAL/
// OSWrapper splits). Tasks (1,204) still has one coherent
// family left after waves 6 (dtors), 7 (ctors) and 8
// (Clone/Serialize/CreateTask): the subtask lifecycle,
// 157 CreateFirstSubTask + 127 CreateNextSubTask +
// 107 ControlSubTask + 83 CreateSubTask = 474 uncovered
// symbols, all `CTask* f(CPed*)` except CreateSubTask's
// `(int[, CPed*])` switch form. Auditing every body in
// source/game/Task/*.cpp (plus same-TU helpers, two levels)
// shows they switch on m_pSubTask->GetTaskType(), read
// scalar/pointer fields of self/ped/target, and return a new
// task (pool ctor, wave 7), m_pSubTask, or nullptr; 43 reach
// FindPlayerPed, 84 rand(), a few speech/weapon/streaming
// helpers gated on the seeded state below. This file calls
// all 474; no exclusions.
//
// Strategy (fake-pool / seeded-global patterns of
// test_tasks.cpp and test_wave6/7/8.cpp, generalised):
//  - Per-side fake pools installed in every CPools global:
//    task (0xA8), allocator (0x30), point/node/patrol route
//    dedicated; ped/vehicle/building/object/dummy/colmodel/
//    event/ped-intelligence/attractor/ptr-node/entry-info
//    share one 0x4000 storage whose slot 0 is the fake entity
//    (flags[0]=1, rest free), so pool scans see exactly one
//    occupied slot and pool allocations land in compared
//    storage. CReferences::pEmptyList gets a fake node list,
//    CWorld::Players[0] points at the fake ped (PlayerInFocus
//    0, so FindPlayerPed returns it), CTimer is seeded, the
//    save work buffer is seeded (real Serialize on self),
//    rand() reseeded per side.
//  - Self object 0xA8: zero / small-int pattern ([1,0,0,0] /
//    [2,0,0,0] repeated, so aligned int/short/bool/enum/id
//    fields stay in domain; float fields are tiny denormals,
//    a stated scope limit) with every 8-byte lane set to the
//    fake entity, the real class vtable planted per side
//    (self virtuals -- CreateFirstSubTask, MakeAbortable,
//    Clone, SetSubTask -- run the real bodies; recording
//    fake vtable only if a vtable symbol does not resolve,
//    e.g. abstract classes), m_pParent and m_pSubTask set to
//    the recording fake subtask.
//  - Recording fake subtask: vtable slots per Task.h/
//    TaskComplex.h (0 D1, 1 D0, 2 Clone, 3 GetSubTask,
//    4 IsSimpleTask, 5 GetTaskType, 6 StopTimer,
//    7 MakeAbortable, 8 Serialize, 9 SetSubTask, 10/11/12
//    Create{Next,First}/Control). GetTaskType returns the
//    iteration type (203/704/903/1302, the commonest switch
//    constants in the audited bodies), Clone/Create* return
//    the subtask itself, MakeAbortable returns 1/0 by
//    iteration, SetSubTask stores its argument (it does not
//    delete the old subtask -- fixture deviation, identical
//    on both sides), D0/StopTimer record. Call counts,
//    abort priority/nullness and recorded this-pointers
//    (classified per side) are compared. Subtask fields
//    beyond the planted slots are the small-int pattern with
//    entity lanes, so direct field reads stay in domain.
//  - Fake ped 0x1000, curated zeroed state: generic recording
//    vtable (virtuals return 0), position/heading, identity
//    matrix, m_pPedIntelligence -> fake intelligence (zeroed
//    task manager/event handler/event group, m_pPed back-
//    pointer), m_pPlayerData/m_pPedStats -> aux buffer,
//    m_pMyVehicle/ground/lock-on -> fake entity, health 100,
//    weapon slots zeroed (unarmed), in-vehicle flag byte
//    +0x585 and ped type +0x720 varied by iteration. Fake
//    entity/vehicle/target 0x4000 likewise: generic vtable,
//    position, velocity +0x68, model index 1, type byte
//    +0x5A cycled 3/2/3/4. All fixture buffers are
//    1024-aligned so pointer-lane low bits (flag bytes read
//    out of pointer fields) are deterministically zero on
//    both sides.
//  - CreateSubTask int argument cycles 1302/903/203/704 (the
//    commonest CreateSubTask constants in the audited
//    bodies). Return pointer is classified (null / pool
//    slot / subtask / self / ped / entity offset / other);
//    self, subtask, ped, entity, intelligence, aux, matrix,
//    all pool storage/flags/freeIndex and reference nodes
//    are compared with pointer lanes normalised (fixture
//    offsets, per-library vtable/function lanes, heap
//    pointees over 0x1C, pattern padding masked).
//  - Cases split to <=8 symbols so one crash blocks <=8.
//
// Honest scope: null-target / null-subtask branches are not
// exercised (lanes are always the fake entity and m_pSubTask
// is always the fake subtask -- several bodies dereference
// both without a null check, quirk kept); float fields of
// self/subtask are zero or denormal-tiny; ped/entity state
// beyond the seeded offsets is zero, so speech/weapon/
// streaming helpers run their empty-state gates, not live
// audio/weapon/model state; globals defined only in the
// original (extern asm names) are shared between sides, so a
// body mutating one can make the second side see mutated
// state -- recorded as a failure for triage, not hidden.
#include "../framework.h"

#include <cstdlib>
#include <initializer_list>

namespace {

void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}
template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}
bool ptrLike(uint64_t v) {
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
}

// Recording fake subtask (vtable slots: see header).
struct Rec {
    int d0 = 0, clone = 0, type = 0, sub = 0, simple = 0;
    int stop = 0, abort = 0, ser = 0, setsub = 0;
    int createNext = 0, createFirst = 0, control = 0;
    void* d0Seq[8] = {};
    void* stopSeq[8] = {};
    int abortPrio = 0;
    bool abortPedNull = true, abortEventNull = true;
    void reset() { *this = Rec{}; }
};
Rec g_rec;

void fakeD1(void*) {}
void fakeD0(void* self) {
    if (g_rec.d0 < 8) g_rec.d0Seq[g_rec.d0] = self;
    ++g_rec.d0;
}
void* fakeClone(void* self) {
    ++g_rec.clone;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* fakeGetSubTask(void* self) {
    ++g_rec.sub;
    return get<void*>(static_cast<unsigned char*>(self), 0x10);
}
int fakeIsSimple(void* self) {
    ++g_rec.simple;
    return get<int>(static_cast<unsigned char*>(self), 0x1C);
}
int fakeGetTaskType(void* self) {
    ++g_rec.type;
    return get<int>(static_cast<unsigned char*>(self), 0x18);
}
void fakeStopTimer(void* self, const void*) {
    if (g_rec.stop < 8) g_rec.stopSeq[g_rec.stop] = self;
    ++g_rec.stop;
}
int fakeMakeAbortable(void* self, void* ped, int prio,
                      const void* event) {
    ++g_rec.abort;
    g_rec.abortPrio = prio;
    g_rec.abortPedNull = ped == nullptr;
    g_rec.abortEventNull = event == nullptr;
    return get<int>(static_cast<unsigned char*>(self), 0x28);
}
void fakeSerialize(void*) { ++g_rec.ser; }
int fakeSetSubTask(void* self, void* sub) {
    ++g_rec.setsub;
    put<void*>(static_cast<unsigned char*>(self), 0x10, sub);
    return 1; // also ProcessPed's bool on slot 9
}
void* fakeCreateNext(void* self, void*) {
    ++g_rec.createNext;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* fakeCreateFirst(void* self, void*) {
    ++g_rec.createFirst;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* fakeControl(void* self, void*) {
    ++g_rec.control;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&fakeD1),           // 0 D1
    reinterpret_cast<void*>(&fakeD0),           // 1 D0
    reinterpret_cast<void*>(&fakeClone),        // 2 Clone
    reinterpret_cast<void*>(&fakeGetSubTask),   // 3 GetSubTask
    reinterpret_cast<void*>(&fakeIsSimple),     // 4 IsSimpleTask
    reinterpret_cast<void*>(&fakeGetTaskType),  // 5 GetTaskType
    reinterpret_cast<void*>(&fakeStopTimer),    // 6 StopTimer
    reinterpret_cast<void*>(&fakeMakeAbortable),// 7 MakeAbortable
    reinterpret_cast<void*>(&fakeSerialize),    // 8 Serialize
    reinterpret_cast<void*>(&fakeSetSubTask),   // 9 SetSubTask
    reinterpret_cast<void*>(&fakeCreateNext),   // 10 CreateNext
    reinterpret_cast<void*>(&fakeCreateFirst),  // 11 CreateFirst
    reinterpret_cast<void*>(&fakeControl),      // 12 Control
    reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1),
};
// Generic ped/entity vtable: every virtual returns 0.
long fakeGeneric(void*) { return 0; }
void* g_genericVtable[128] = {
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
};

// Fake CPool (storage +0x00, flags +0x08, size +0x10,
// freeIndex +0x14), same layout as test_wave6/7/8.cpp.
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
template <int kStride>
struct FakePool {
    static constexpr int kSlots = 16;
    alignas(16) unsigned char storage[kSlots * kStride];
    unsigned char flags[64];
    Pool pool{};
    void** globalSlot = nullptr;
    void* saved = nullptr;
    void reset(unsigned seed) {
        fillPat(storage, sizeof storage, seed);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<unsigned char>(0x80 | (i * 11 & 0x7F));
        pool.storage = storage;
        pool.flags = flags;
        pool.size = kSlots;
        pool.freeIndex = 1;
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
    long offsetOf(uint64_t p) const {
        const uint64_t base = reinterpret_cast<uint64_t>(storage);
        if (p >= base && p < base + sizeof storage)
            return static_cast<long>(p - base);
        return -1;
    }
};

// Shared-storage pools (see header): slot 0 is the fake entity.
const char* const kSharedPools[12] = {
    "_ZN6CPools25ms_pPtrNodeSingleLinkPoolE",
    "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE",
    "_ZN6CPools21ms_pEntryInfoNodePoolE",
    "_ZN6CPools11ms_pPedPoolE",
    "_ZN6CPools15ms_pVehiclePoolE",
    "_ZN6CPools16ms_pBuildingPoolE",
    "_ZN6CPools14ms_pObjectPoolE",
    "_ZN6CPools13ms_pDummyPoolE",
    "_ZN6CPools16ms_pColModelPoolE",
    "_ZN6CPools13ms_pEventPoolE",
    "_ZN6CPools23ms_pPedIntelligencePoolE",
    "_ZN6CPools20ms_pPedAttractorPoolE",
};

struct Side {
    FakePool<0xA8> task;
    FakePool<0x30> alloc;
    FakePool<0x64> point;
    FakePool<0x24> node;
    FakePool<0x1A4> patrol;
    alignas(1024) unsigned char entBuf[0x4000];
    alignas(1024) unsigned char pedBuf[0x1000];
    alignas(1024) unsigned char objBuf[0xA8];
    alignas(1024) unsigned char subBuf[0xA8];
    alignas(1024) unsigned char intelBuf[0x400];
    alignas(1024) unsigned char auxBuf[0x1000];
    alignas(1024) unsigned char matBuf[0x80];
    Pool shared[12]{};
    unsigned char sharedFlags[12][64];
    struct RefNode { void* next; void* ref; };
    RefNode nodes[64];
    unsigned char workBuf[0x1000];
};

struct Guards {
    Side o, r;
    struct Slot { void** slot = nullptr; void* saved = nullptr; };
    Slot slots[40];
    int nslots = 0;
    void** refSlotO = nullptr;
    void** refSlotR = nullptr;
    unsigned char* playersO = nullptr;
    unsigned char* playersR = nullptr;
    unsigned char savedPlayersO[0x400];
    unsigned char savedPlayersR[0x400];
    unsigned char* focusO = nullptr; // uint8 in original
    unsigned char* focusR = nullptr;
    unsigned char savedFocusO = 0, savedFocusR = 0;
    uint32_t* timeO = nullptr; uint32_t* timeR = nullptr;
    uint32_t* frameO = nullptr; uint32_t* frameR = nullptr;
    float* stepO = nullptr; float* stepR = nullptr;
    unsigned char** workPtrO = nullptr; unsigned char** workPtrR = nullptr;
    uint32_t* workPosO = nullptr; uint32_t* workPosR = nullptr;
    uint32_t* workSizeO = nullptr; uint32_t* workSizeR = nullptr;
    unsigned char* fenceO = nullptr; unsigned char* fenceR = nullptr;
    uint32_t sTimeO = 0, sTimeR = 0, sFrameO = 0, sFrameR = 0;
    float sStepO = 0, sStepR = 0;
    unsigned char* sWorkPtrO = nullptr; unsigned char* sWorkPtrR = nullptr;
    uint32_t sWorkPosO = 0, sWorkPosR = 0, sWorkSizeO = 0, sWorkSizeR = 0;
    unsigned char sFenceO = 0, sFenceR = 0;

    bool installPool(dt::Ctx& c, const char* sym, Pool* po, Pool* pr) {
        void** so = c.orig<void**>(sym);
        void** sr = c.rev<void**>(sym);
        if (!so || !sr) { c.check(false, sym); return false; }
        slots[nslots++] = {so, *so}; *so = po;
        slots[nslots++] = {sr, *sr}; *sr = pr;
        return true;
    }
    template <typename T>
    bool resolve(dt::Ctx& c, const char* sym, T*& po, T*& pr,
                 bool required) {
        po = c.orig<T*>(sym);
        pr = c.rev<T*>(sym);
        if (required && (!po || !pr)) { c.check(false, sym); return false; }
        return true;
    }
    bool install(dt::Ctx& c) {
        bool ok = true;
        ok = o.task.install(c, "_ZN6CPools12ms_pTaskPoolE", true) && ok;
        ok = r.task.install(c, "_ZN6CPools12ms_pTaskPoolE", false) && ok;
        ok = o.alloc.install(c, "_ZN6CPools21ms_pTaskAllocatorPoolE", true) && ok;
        ok = r.alloc.install(c, "_ZN6CPools21ms_pTaskAllocatorPoolE", false) && ok;
        ok = o.point.install(c, "_ZN6CPools18ms_pPointRoutePoolE", true) && ok;
        ok = r.point.install(c, "_ZN6CPools18ms_pPointRoutePoolE", false) && ok;
        ok = o.node.install(c, "_ZN6CPools17ms_pNodeRoutePoolE", true) && ok;
        ok = r.node.install(c, "_ZN6CPools17ms_pNodeRoutePoolE", false) && ok;
        ok = o.patrol.install(c, "_ZN6CPools19ms_pPatrolRoutePoolE", true) && ok;
        ok = r.patrol.install(c, "_ZN6CPools19ms_pPatrolRoutePoolE", false) && ok;
        for (int i = 0; i < 12; ++i)
            ok = installPool(c, kSharedPools[i], &o.shared[i],
                             &r.shared[i]) && ok;
        {
            void** so = c.orig<void**>("_ZN11CReferences10pEmptyListE");
            void** sr = c.rev<void**>("_ZN11CReferences10pEmptyListE");
            if (!so || !sr) { c.check(false, "pEmptyList"); ok = false; }
            else {
                slots[nslots++] = {so, *so};
                slots[nslots++] = {sr, *sr};
                refSlotO = so; refSlotR = sr;
            }
        }
        ok = resolve(c, "_ZN6CWorld7PlayersE", playersO, playersR, true) && ok;
        ok = resolve(c, "_ZN6CWorld13PlayerInFocusE", focusO, focusR, true) && ok;
        ok = resolve(c, "_ZN6CTimer22m_snTimeInMillisecondsE", timeO, timeR, true) && ok;
        ok = resolve(c, "_ZN6CTimer14m_FrameCounterE", frameO, frameR, true) && ok;
        ok = resolve(c, "_ZN6CTimer12ms_fTimeStepE", stepO, stepR, true) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage14_ms_WorkBufferE", workPtrO, workPtrR, false) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage16ms_WorkBufferPosE", workPosO, workPosR, false) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage17ms_WorkBufferSizeE", workSizeO, workSizeR, false) && ok;
        ok = resolve(c, "UseDataFence", fenceO, fenceR, false) && ok;
        if (playersO) std::memcpy(savedPlayersO, playersO, sizeof savedPlayersO);
        if (playersR) std::memcpy(savedPlayersR, playersR, sizeof savedPlayersR);
        if (focusO) savedFocusO = *focusO;
        if (focusR) savedFocusR = *focusR;
        if (timeO) { sTimeO = *timeO; sTimeR = *timeR; }
        if (frameO) { sFrameO = *frameO; sFrameR = *frameR; }
        if (stepO) { sStepO = *stepO; sStepR = *stepR; }
        if (workPtrO) sWorkPtrO = *workPtrO;
        if (workPtrR) sWorkPtrR = *workPtrR;
        if (workPosO) sWorkPosO = *workPosO;
        if (workPosR) sWorkPosR = *workPosR;
        if (workSizeO) sWorkSizeO = *workSizeO;
        if (workSizeR) sWorkSizeR = *workSizeR;
        if (fenceO) sFenceO = *fenceO;
        if (fenceR) sFenceR = *fenceR;
        return ok;
    }

    static void seedSide(Side& s, int iter) {
        static const int kSubType[4] = {203, 704, 903, 1302};
        static const int kEntType[4] = {3, 2, 3, 4};
        s.task.reset(0x33 + iter);
        s.alloc.reset(0x41 + iter);
        s.point.reset(0x31);
        s.node.reset(0x47);
        s.patrol.reset(0x59);
        // Entity / vehicle / target (shared-pool slot 0).
        std::memset(s.entBuf, 0, sizeof s.entBuf);
        put<void*>(s.entBuf, 0, g_genericVtable);
        const float p = 10.0f + iter;
        put<float>(s.entBuf, 0x08, p);       // m_transform translate
        put<float>(s.entBuf, 0x0C, p + 10.0f);
        put<float>(s.entBuf, 0x10, 3.0f);
        put<float>(s.entBuf, 0x14, 0.5f);    // heading
        put<void*>(s.entBuf, 0x18, s.matBuf); // m_pMat
        put<int16_t>(s.entBuf, 0x32, 1);     // m_nModelIndex
        s.entBuf[0x5A] = static_cast<unsigned char>(kEntType[iter]);
        put<float>(s.entBuf, 0x68, 3.0f + iter); // m_vecMoveSpeed
        put<float>(s.entBuf, 0x6C, 4.0f);
        put<float>(s.entBuf, 0xB0, 1000.0f); // m_fMass
        // Identity matrix + position.
        std::memset(s.matBuf, 0, sizeof s.matBuf);
        put<float>(s.matBuf, 0x00, 1.0f);
        put<float>(s.matBuf, 0x14, 1.0f);
        put<float>(s.matBuf, 0x28, 1.0f);
        put<float>(s.matBuf, 0x30, p);
        put<float>(s.matBuf, 0x34, p + 10.0f);
        put<float>(s.matBuf, 0x38, 3.0f);
        // Intelligence: zeroed task manager / event handler /
        // event group, m_pPed back-pointer, sense ranges.
        std::memset(s.intelBuf, 0, sizeof s.intelBuf);
        put<void*>(s.intelBuf, 0, s.pedBuf);
        put<float>(s.intelBuf, 0x168, 15.0f);
        put<float>(s.intelBuf, 0x16C, 30.0f);
        put<float>(s.intelBuf, 0x174, 30.0f);
        // Aux (player data / ped stats).
        std::memset(s.auxBuf, 0, sizeof s.auxBuf);
        put<void*>(s.auxBuf, 0, g_genericVtable);
        put<void*>(s.auxBuf, 0x400, g_genericVtable);
        // Ped: curated zeroed state (see header).
        std::memset(s.pedBuf, 0, sizeof s.pedBuf);
        put<void*>(s.pedBuf, 0, g_genericVtable);
        put<float>(s.pedBuf, 0x08, p + 1.0f);
        put<float>(s.pedBuf, 0x0C, p + 11.0f);
        put<float>(s.pedBuf, 0x10, 3.0f);
        put<float>(s.pedBuf, 0x14, 0.5f);
        put<void*>(s.pedBuf, 0x18, s.matBuf);
        put<int16_t>(s.pedBuf, 0x32, 1);
        s.pedBuf[0x5A] = 3; // entity type: ped
        put<float>(s.pedBuf, 0xB0, 70.0f);
        put<void*>(s.pedBuf, 0x538, s.intelBuf); // m_pPedIntelligence
        put<void*>(s.pedBuf, 0x540, s.auxBuf);   // m_pPlayerData
        if (iter == 1 || iter == 3)
            s.pedBuf[0x585] = 1; // in-vehicle flag byte
        put<float>(s.pedBuf, 0x6AC, 100.0f); // m_nHealth
        put<float>(s.pedBuf, 0x6B0, 100.0f); // m_nMaxHealth
        put<float>(s.pedBuf, 0x6C4, 0.5f);   // m_fCurrentHeading
        put<float>(s.pedBuf, 0x6C8, 0.5f);   // m_fDesiredHeading
        put<void*>(s.pedBuf, 0x6D8, s.entBuf); // m_pGroundPhysical
        put<void*>(s.pedBuf, 0x6F8, s.entBuf); // m_pEntityStandingOn
        put<void*>(s.pedBuf, 0x708, s.entBuf); // m_pMyVehicle
        put<int>(s.pedBuf, 0x720, iter == 2 ? 5 : 0); // m_nPedType
        put<void*>(s.pedBuf, 0x728, s.auxBuf + 0x400); // m_pPedStats
        put<void*>(s.pedBuf, 0x8E0, s.entBuf); // m_pEntLockOnTarget
        put<void*>(s.pedBuf, 0x910, s.entBuf); // m_pEntLookEntity
        // Self object + recording subtask: small-int pattern,
        // entity lanes (vtable/parent/subtask planted by caller).
        for (unsigned char* buf : {s.objBuf, s.subBuf}) {
            if (iter == 0 || iter == 3) {
                std::memset(buf, 0, 0xA8);
            } else {
                const unsigned char v = iter == 1 ? 1 : 2;
                for (int i = 0; i < 0xA8; ++i)
                    buf[i] = (i % 4 == 0) ? v : 0;
            }
            for (int off = 0; off < 0xA8; off += 8)
                put<void*>(buf, off, s.entBuf);
        }
        put<void*>(s.subBuf, 0, g_fakeVtable);
        put<void*>(s.subBuf, 0x10, s.subBuf); // GetSubTask chain
        put<int>(s.subBuf, 0x18, kSubType[iter]);
        put<int>(s.subBuf, 0x1C, iter & 1);   // IsSimpleTask
        put<void*>(s.subBuf, 0x20, s.subBuf); // Clone/Create* return
        put<int>(s.subBuf, 0x28, iter == 1 ? 0 : 1); // MakeAbortable
        // Shared pools over entBuf storage.
        for (int i = 0; i < 12; ++i) {
            for (int j = 0; j < 64; ++j)
                s.sharedFlags[i][j] =
                    static_cast<unsigned char>(0x80 | (j * 11 & 0x7F));
            s.sharedFlags[i][0] = 1; // slot 0 occupied, ref == 1
            s.shared[i].storage = s.entBuf;
            s.shared[i].flags = s.sharedFlags[i];
            s.shared[i].size = 16;
            s.shared[i].freeIndex = 1;
            s.shared[i].owns = 0x5A;
            s.shared[i].deal = 0xA5;
            std::memset(s.shared[i].pad, 0x3C, sizeof s.shared[i].pad);
        }
        for (int i = 0; i < 64; ++i) {
            s.nodes[i].next = i + 1 < 64
                                  ? static_cast<void*>(&s.nodes[i + 1])
                                  : nullptr;
            s.nodes[i].ref = nullptr;
        }
        fillPat(s.workBuf, sizeof s.workBuf, 0x91);
    }
    void resetSide(bool origSide, int iter) {
        Side& s = origSide ? o : r;
        seedSide(s, iter);
        if (origSide) {
            if (refSlotO) *refSlotO = &o.nodes[0];
            if (playersO) {
                std::memset(playersO, 0, 0x400);
                put<void*>(playersO, 0, o.pedBuf);
            }
            if (focusO) *focusO = 0;
            if (workPtrO) *workPtrO = o.workBuf;
        } else {
            if (refSlotR) *refSlotR = &r.nodes[0];
            if (playersR) {
                std::memset(playersR, 0, 0x400);
                put<void*>(playersR, 0, r.pedBuf);
            }
            if (focusR) *focusR = 0;
            if (workPtrR) *workPtrR = r.workBuf;
        }
        if (timeO) *timeO = 100000u + iter * 1111u;
        if (timeR) *timeR = 100000u + iter * 1111u;
        if (frameO) *frameO = 777u + iter;
        if (frameR) *frameR = 777u + iter;
        if (stepO) *stepO = 0.5f;
        if (stepR) *stepR = 0.5f;
        if (workPosO) *workPosO = 0;
        if (workPosR) *workPosR = 0;
        if (workSizeO) *workSizeO = 0x800;
        if (workSizeR) *workSizeR = 0x800;
        if (fenceO) *fenceO = 0;
        if (fenceR) *fenceR = 0;
        std::srand(4242 + iter);
    }
    ~Guards() {
        o.task.restore(); r.task.restore();
        o.alloc.restore(); r.alloc.restore();
        o.point.restore(); r.point.restore();
        o.node.restore(); r.node.restore();
        o.patrol.restore(); r.patrol.restore();
        for (int i = nslots - 1; i >= 0; --i)
            *slots[i].slot = slots[i].saved;
        if (playersO) std::memcpy(playersO, savedPlayersO, sizeof savedPlayersO);
        if (playersR) std::memcpy(playersR, savedPlayersR, sizeof savedPlayersR);
        if (focusO) *focusO = savedFocusO;
        if (focusR) *focusR = savedFocusR;
        if (timeO) *timeO = sTimeO;
        if (timeR) *timeR = sTimeR;
        if (frameO) *frameO = sFrameO;
        if (frameR) *frameR = sFrameR;
        if (stepO) *stepO = sStepO;
        if (stepR) *stepR = sStepR;
        if (workPtrO) *workPtrO = sWorkPtrO;
        if (workPtrR) *workPtrR = sWorkPtrR;
        if (workPosO) *workPosO = sWorkPosO;
        if (workPosR) *workPosR = sWorkPosR;
        if (workSizeO) *workSizeO = sWorkSizeO;
        if (workSizeR) *workSizeR = sWorkSizeR;
        if (fenceO) *fenceO = sFenceO;
        if (fenceR) *fenceR = sFenceR;
    }
};

// Classify a pointer against one side's fixtures.
long ptrClass(Side& s, const void* p) {
    if (!p) return -1;
    const uint64_t v = reinterpret_cast<uint64_t>(p);
    long t = s.task.offsetOf(v);
    if (t >= 0) return t / 0xA8;
    long a = s.alloc.offsetOf(v);
    if (a >= 0) return 0x100 + a / 0x30;
    auto rel = [](uint64_t v, const void* base, size_t n) -> long {
        const uint64_t b = reinterpret_cast<uint64_t>(base);
        return v >= b && v < b + n ? static_cast<long>(v - b) : -1;
    };
    long e = rel(v, s.entBuf, sizeof s.entBuf);
    if (e >= 0) return 0x1000 + e;
    if (rel(v, s.subBuf, sizeof s.subBuf) >= 0) return 0x2000;
    if (rel(v, s.objBuf, sizeof s.objBuf) >= 0) return 0x2001;
    if (rel(v, s.pedBuf, sizeof s.pedBuf) >= 0) return 0x2002;
    long i = rel(v, s.intelBuf, sizeof s.intelBuf);
    if (i >= 0) return 0x3000 + i;
    long x = rel(v, s.auxBuf, sizeof s.auxBuf);
    if (x >= 0) return 0x4000 + x;
    if (rel(v, s.matBuf, sizeof s.matBuf) >= 0) return 0x5000;
    return 0x7FFF; // heap/other, both sides must agree on class
}

// Compare buffers with pointer-lane normalisation (wave 8).
void expectNorm(dt::Ctx& c, const unsigned char* obuf,
                const unsigned char* rbuf, size_t n, Guards& g,
                const void* fnO, const void* fnR, int patSeed,
                const char* what) {
    static unsigned char ob[0x2000], rb[0x2000];
    std::memcpy(ob, obuf, n);
    std::memcpy(rb, rbuf, n);
    if (patSeed >= 0) {
        for (size_t i = 0; i < n; ++i) {
            unsigned char pat = static_cast<unsigned char>(
                patSeed + i * 37 + (i >> 3));
            if (ob[i] == pat) rb[i] = pat;
        }
    }
    const uint64_t fo = reinterpret_cast<uint64_t>(fnO);
    const uint64_t fr = reinterpret_cast<uint64_t>(fnR);
    auto relOff = [](uint64_t p, const void* base, size_t size) -> long {
        const uint64_t b = reinterpret_cast<uint64_t>(base);
        return p >= b && p < b + size ? static_cast<long>(p - b) : -1;
    };
    for (size_t off = 0; off + 8 <= n; off += 8) {
        const uint64_t a = get<uint64_t>(ob, off);
        const uint64_t b = get<uint64_t>(rb, off);
        if (a == b) continue;
        if (off == 0) { // vtable lane
            put<uint64_t>(ob, off, 0xB000);
            put<uint64_t>(rb, off, 0xB000);
            continue;
        }
        if (!ptrLike(a) || !ptrLike(b)) continue;
        long pa = -1, pb = -1;
        auto tryPool = [&](auto& poolO, auto& poolR) {
            if (pa >= 0) return;
            pa = poolO.offsetOf(a);
            pb = poolR.offsetOf(b);
            if (pa < 0) pb = -1;
        };
        tryPool(g.o.task, g.r.task);
        tryPool(g.o.alloc, g.r.alloc);
        tryPool(g.o.point, g.r.point);
        tryPool(g.o.node, g.r.node);
        tryPool(g.o.patrol, g.r.patrol);
        auto tryBuf = [&](const void* baseO, const void* baseR,
                          size_t size, long tag) {
            if (pa >= 0) return;
            long oa = relOff(a, baseO, size);
            long ob2 = relOff(b, baseR, size);
            if (oa >= 0 && ob2 >= 0) { pa = tag + oa; pb = tag + ob2; }
        };
        tryBuf(g.o.entBuf, g.r.entBuf, sizeof g.o.entBuf, 0x10000);
        tryBuf(g.o.pedBuf, g.r.pedBuf, sizeof g.o.pedBuf, 0x20000);
        tryBuf(g.o.objBuf, g.r.objBuf, sizeof g.o.objBuf, 0x30000);
        tryBuf(g.o.subBuf, g.r.subBuf, sizeof g.o.subBuf, 0x40000);
        tryBuf(g.o.intelBuf, g.r.intelBuf, sizeof g.o.intelBuf, 0x50000);
        tryBuf(g.o.auxBuf, g.r.auxBuf, sizeof g.o.auxBuf, 0x60000);
        tryBuf(g.o.matBuf, g.r.matBuf, sizeof g.o.matBuf, 0x70000);
        tryBuf(g.o.nodes, g.r.nodes, sizeof g.o.nodes, 0x80000);
        if (pa >= 0 && pa == pb) {
            put<uint64_t>(ob, off, 0xB001);
            put<uint64_t>(rb, off, 0xB001);
            continue;
        }
        const bool nearO = a > fo - 0x8000000 && a < fo + 0x8000000;
        const bool nearR = b > fr - 0x8000000 && b < fr + 0x8000000;
        if (nearO && nearR) { // vtable / function lane
            put<uint64_t>(ob, off, 0xB002);
            put<uint64_t>(rb, off, 0xB002);
        } else if (!nearO && !nearR && pa < 0 && pb < 0) {
            // Heap pointee (clone/string): compare head with
            // its vtable lane masked (wave 8).
            unsigned char ha[0x1C], hb[0x1C];
            std::memcpy(ha, reinterpret_cast<const void*>(a), sizeof ha);
            std::memcpy(hb, reinterpret_cast<const void*>(b), sizeof hb);
            std::memset(ha, 0, 8);
            std::memset(hb, 0, 8);
            c.expectMem(ha, hb, sizeof ha, what);
            put<uint64_t>(ob, off, 0xB003);
            put<uint64_t>(rb, off, 0xB003);
        }
    }
    c.expectMem(ob, rb, n, what);
}

void expectSideState(dt::Ctx& c, Guards& g, const void* fnO,
                     const void* fnR, int iter, const char* what) {
    expectNorm(c, g.o.objBuf, g.r.objBuf, 0xA8, g, fnO, fnR, -1, what);
    expectNorm(c, g.o.subBuf, g.r.subBuf, 0xA8, g, fnO, fnR, -1, what);
    expectNorm(c, g.o.pedBuf, g.r.pedBuf, sizeof g.o.pedBuf, g, fnO,
               fnR, -1, what);
    expectNorm(c, g.o.entBuf, g.r.entBuf, 0x1000, g, fnO, fnR, -1, what);
    expectNorm(c, g.o.intelBuf, g.r.intelBuf, sizeof g.o.intelBuf, g,
               fnO, fnR, -1, what);
    expectNorm(c, g.o.auxBuf, g.r.auxBuf, sizeof g.o.auxBuf, g, fnO,
               fnR, -1, what);
    expectNorm(c, g.o.matBuf, g.r.matBuf, sizeof g.o.matBuf, g, fnO,
               fnR, -1, what);
    expectNorm(c, g.o.task.storage, g.r.task.storage,
               sizeof g.o.task.storage, g, fnO, fnR, 0x33 + iter, what);
    expectNorm(c, g.o.alloc.storage, g.r.alloc.storage,
               sizeof g.o.alloc.storage, g, fnO, fnR, 0x41 + iter, what);
    expectNorm(c, g.o.point.storage, g.r.point.storage,
               sizeof g.o.point.storage, g, fnO, fnR, 0x31, what);
    expectNorm(c, g.o.node.storage, g.r.node.storage,
               sizeof g.o.node.storage, g, fnO, fnR, 0x47, what);
    expectNorm(c, g.o.patrol.storage, g.r.patrol.storage,
               sizeof g.o.patrol.storage, g, fnO, fnR, 0x59, what);
    c.expectMem(g.o.task.flags, g.r.task.flags, sizeof g.o.task.flags, what);
    c.expectMem(g.o.alloc.flags, g.r.alloc.flags, sizeof g.o.alloc.flags, what);
    c.expectMem(g.o.point.flags, g.r.point.flags, sizeof g.o.point.flags, what);
    c.expectMem(g.o.node.flags, g.r.node.flags, sizeof g.o.node.flags, what);
    c.expectMem(g.o.patrol.flags, g.r.patrol.flags, sizeof g.o.patrol.flags, what);
    c.expectEq<int>(g.o.task.pool.freeIndex, g.r.task.pool.freeIndex, what);
    c.expectEq<int>(g.o.alloc.pool.freeIndex, g.r.alloc.pool.freeIndex, what);
    c.expectEq<int>(g.o.point.pool.freeIndex, g.r.point.pool.freeIndex, what);
    c.expectEq<int>(g.o.node.pool.freeIndex, g.r.node.pool.freeIndex, what);
    c.expectEq<int>(g.o.patrol.pool.freeIndex, g.r.patrol.pool.freeIndex, what);
    for (int i = 0; i < 12; ++i) {
        c.expectMem(g.o.sharedFlags[i], g.r.sharedFlags[i], 64, what);
        c.expectEq<int>(g.o.shared[i].freeIndex, g.r.shared[i].freeIndex,
                        what);
    }
    long nextO[64], nextR[64], refO[64], refR[64];
    for (int i = 0; i < 64; ++i) {
        nextO[i] = ptrClass(g.o, g.o.nodes[i].next);
        nextR[i] = ptrClass(g.r, g.r.nodes[i].next);
        refO[i] = ptrClass(g.o, g.o.nodes[i].ref);
        refR[i] = ptrClass(g.r, g.r.nodes[i].ref);
    }
    c.expectMem(nextO, nextR, sizeof nextO, what);
    c.expectMem(refO, refR, sizeof refO, what);
}

void expectRecEq(dt::Ctx& c, Guards& g, const Rec& o, const Rec& r,
                 const char* what) {
    bool ok = o.d0 == r.d0 && o.clone == r.clone && o.type == r.type &&
              o.sub == r.sub && o.simple == r.simple &&
              o.stop == r.stop && o.abort == r.abort && o.ser == r.ser &&
              o.setsub == r.setsub && o.createNext == r.createNext &&
              o.createFirst == r.createFirst && o.control == r.control &&
              o.abortPrio == r.abortPrio &&
              o.abortPedNull == r.abortPedNull &&
              o.abortEventNull == r.abortEventNull;
    for (int i = 0; i < 8 && ok; ++i)
        ok = ptrClass(g.o, o.d0Seq[i]) == ptrClass(g.r, r.d0Seq[i]) &&
             ptrClass(g.o, o.stopSeq[i]) == ptrClass(g.r, r.stopSeq[i]);
    c.check(ok, what);
}

// kind: 0 (CPed*), 1 (int, CPed*), 2 (int), 3 (CPed*, int),
//       4 (int, CPed*, bool)
struct Entry { const char* sym; const char* vtable; int kind; };

void runEntry(dt::Ctx& c, const Entry& e, Guards& g) {
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    void* ovt = c.origFn(e.vtable);
    void* rvt = c.revFn(e.vtable);
    static const int kCreateArg[4] = {1302, 903, 203, 704};
    for (int iter = 0; iter < 4; ++iter) {
        void* retO = nullptr;
        void* retR = nullptr;
        Rec recO, recR;
        for (int side = 0; side < 2; ++side) {
            const bool origSide = side == 0;
            Side& s = origSide ? g.o : g.r;
            g.resetSide(origSide, iter);
            void* vt = origSide ? ovt : rvt;
            put<void*>(s.objBuf, 0,
                       vt ? static_cast<unsigned char*>(vt) + 0x10
                          : static_cast<void*>(g_fakeVtable));
            put<void*>(s.objBuf, 0x08, s.subBuf); // m_pParent
            put<void*>(s.objBuf, 0x10, s.subBuf); // m_pSubTask
            put<void*>(s.subBuf, 0x08, s.objBuf);
            g_rec.reset();
            void* fn = origSide ? fnO : fnR;
            void* ret = nullptr;
            switch (e.kind) {
            case 0:
                ret = reinterpret_cast<void* (*)(void*, void*)>(fn)(
                    s.objBuf, s.pedBuf);
                break;
            case 1:
                ret = reinterpret_cast<void* (*)(void*, int, void*)>(fn)(
                    s.objBuf, kCreateArg[iter], s.pedBuf);
                break;
            case 2:
                ret = reinterpret_cast<void* (*)(void*, int)>(fn)(
                    s.objBuf, kCreateArg[iter]);
                break;
            case 3:
                ret = reinterpret_cast<void* (*)(void*, void*, int)>(fn)(
                    s.objBuf, s.pedBuf, kCreateArg[iter]);
                break;
            default:
                ret = reinterpret_cast<void* (*)(void*, int, void*, bool)>(
                    fn)(s.objBuf, kCreateArg[iter], s.pedBuf, iter & 1);
                break;
            }
            if (origSide) { retO = ret; recO = g_rec; }
            else { retR = ret; recR = g_rec; }
        }
        c.expectEq<long>(ptrClass(g.o, retO), ptrClass(g.r, retR), e.sym);
        expectRecEq(c, g, recO, recR, e.sym);
        expectSideState(c, g, fnO, fnR, iter, e.sym);
    }
}

const Entry kEntries[] = {
    {"_ZN21CTaskComplexArrestPed18CreateFirstSubTaskEP4CPed", "_ZTV21CTaskComplexArrestPed", 0}, // CTaskComplexArrestPed::CreateFirstSubTask(CPed*)
    {"_ZN32CTaskComplexAttractorPartnerWait18CreateFirstSubTaskEP4CPed", "_ZTV32CTaskComplexAttractorPartnerWait", 0}, // CTaskComplexAttractorPartnerWait::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexAvoidEntity18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexAvoidEntity", 0}, // CTaskComplexAvoidEntity::CreateFirstSubTask(CPed*)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering18CreateFirstSubTaskEP4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", 0}, // CTaskComplexAvoidOtherPedWhileWandering::CreateFirstSubTask(CPed*)
    {"_ZN21CTaskComplexBeInGroup18CreateFirstSubTaskEP4CPed", "_ZTV21CTaskComplexBeInGroup", 0}, // CTaskComplexBeInGroup::CreateFirstSubTask(CPed*)
    {"_ZN19CTaskComplexBeStill18CreateFirstSubTaskEP4CPed", "_ZTV19CTaskComplexBeStill", 0}, // CTaskComplexBeStill::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexCarDrive", 0}, // CTaskComplexCarDrive::CreateFirstSubTask(CPed*)
    {"_ZN31CTaskComplexCarSlowBeDraggedOut18CreateFirstSubTaskEP4CPed", "_ZTV31CTaskComplexCarSlowBeDraggedOut", 0}, // CTaskComplexCarSlowBeDraggedOut::CreateFirstSubTask(CPed*)
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp18CreateFirstSubTaskEP4CPed", "_ZTV41CTaskComplexCarSlowBeDraggedOutAndStandUp", 0}, // CTaskComplexCarSlowBeDraggedOutAndStandUp::CreateFirstSubTask(CPed*)
    {"_ZN16CTaskComplexChat18CreateFirstSubTaskEP4CPed", "_ZTV16CTaskComplexChat", 0}, // CTaskComplexChat::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexCopInCar18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexCopInCar", 0}, // CTaskComplexCopInCar::CreateFirstSubTask(CPed*)
    {"_ZN42CTaskComplexCrossRoadLookAndAchieveHeading18CreateFirstSubTaskEP4CPed", "_ZTV42CTaskComplexCrossRoadLookAndAchieveHeading", 0}, // CTaskComplexCrossRoadLookAndAchieveHeading::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexDestroyCar18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexDestroyCar", 0}, // CTaskComplexDestroyCar::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexDestroyCarArmed18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexDestroyCarArmed", 0}, // CTaskComplexDestroyCarArmed::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexDestroyCarMelee18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexDestroyCarMelee", 0}, // CTaskComplexDestroyCarMelee::CreateFirstSubTask(CPed*)
    {"_ZN15CTaskComplexDie18CreateFirstSubTaskEP4CPed", "_ZTV15CTaskComplexDie", 0}, // CTaskComplexDie::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexDieInCar18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexDieInCar", 0}, // CTaskComplexDieInCar::CreateFirstSubTask(CPed*)
    {"_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp18CreateFirstSubTaskEP4CPed", "_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp", 0}, // CTaskComplexDiveFromAttachedEntityAndGetUp::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexDragPedFromCar18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexDragPedFromCar", 0}, // CTaskComplexDragPedFromCar::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexDriveFireTruck18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexDriveFireTruck", 0}, // CTaskComplexDriveFireTruck::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexDrivePointRoute18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexDrivePointRoute", 0}, // CTaskComplexDrivePointRoute::CreateFirstSubTask(CPed*)
    {"_ZN31CTaskComplexEnterAnyCarAsDriver18CreateFirstSubTaskEP4CPed", "_ZTV31CTaskComplexEnterAnyCarAsDriver", 0}, // CTaskComplexEnterAnyCarAsDriver::CreateFirstSubTask(CPed*)
    {"_ZN29CTaskComplexEnterBoatAsDriver18CreateFirstSubTaskEP4CPed", "_ZTV29CTaskComplexEnterBoatAsDriver", 0}, // CTaskComplexEnterBoatAsDriver::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexEnterCar18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::CreateFirstSubTask(CPed*)
    {"_ZN33CTaskComplexEnterCarAsDriverTimed18CreateFirstSubTaskEP4CPed", "_ZTV33CTaskComplexEnterCarAsDriverTimed", 0}, // CTaskComplexEnterCarAsDriverTimed::CreateFirstSubTask(CPed*)
    {"_ZN36CTaskComplexEnterCarAsPassengerTimed18CreateFirstSubTaskEP4CPed", "_ZTV36CTaskComplexEnterCarAsPassengerTimed", 0}, // CTaskComplexEnterCarAsPassengerTimed::CreateFirstSubTask(CPed*)
    {"_ZN35CTaskComplexEnterCarAsPassengerWait18CreateFirstSubTaskEP4CPed", "_ZTV35CTaskComplexEnterCarAsPassengerWait", 0}, // CTaskComplexEnterCarAsPassengerWait::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexEvasiveCower18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexEvasiveCower", 0}, // CTaskComplexEvasiveCower::CreateFirstSubTask(CPed*)
    {"_ZN31CTaskComplexEvasiveDiveAndGetUp18CreateFirstSubTaskEP4CPed", "_ZTV31CTaskComplexEvasiveDiveAndGetUp", 0}, // CTaskComplexEvasiveDiveAndGetUp::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexEvasiveStep18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexEvasiveStep", 0}, // CTaskComplexEvasiveStep::CreateFirstSubTask(CPed*)
    {"_ZN32CTaskComplexExtinguishFireOnFoot18CreateFirstSubTaskEP4CPed", "_ZTV32CTaskComplexExtinguishFireOnFoot", 0}, // CTaskComplexExtinguishFireOnFoot::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexExtinguishFires18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexExtinguishFires", 0}, // CTaskComplexExtinguishFires::CreateFirstSubTask(CPed*)
    {"_ZN18CTaskComplexFacial18CreateFirstSubTaskEP4CPed", "_ZTV18CTaskComplexFacial", 0}, // CTaskComplexFacial::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexFallAndGetUp18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexFallAndGetUp", 0}, // CTaskComplexFallAndGetUp::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexFallAndStayDown18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexFallAndStayDown", 0}, // CTaskComplexFallAndStayDown::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexFallToDeath18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexFallToDeath", 0}, // CTaskComplexFallToDeath::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexFleeAnyMeans18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexFleeAnyMeans", 0}, // CTaskComplexFleeAnyMeans::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexFleeEntity18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexFleeEntity", 0}, // CTaskComplexFleeEntity::CreateFirstSubTask(CPed*)
    {"_ZN21CTaskComplexFleePoint18CreateFirstSubTaskEP4CPed", "_ZTV21CTaskComplexFleePoint", 0}, // CTaskComplexFleePoint::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexFleeShooting18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexFleeShooting", 0}, // CTaskComplexFleeShooting::CreateFirstSubTask(CPed*)
    {"_ZN32CTaskComplexFollowLeaderAnyMeans18CreateFirstSubTaskEP4CPed", "_ZTV32CTaskComplexFollowLeaderAnyMeans", 0}, // CTaskComplexFollowLeaderAnyMeans::CreateFirstSubTask(CPed*)
    {"_ZN35CTaskComplexFollowLeaderInFormation18CreateFirstSubTaskEP4CPed", "_ZTV35CTaskComplexFollowLeaderInFormation", 0}, // CTaskComplexFollowLeaderInFormation::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexFollowNodeRoute18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexFollowNodeRoute", 0}, // CTaskComplexFollowNodeRoute::CreateFirstSubTask(CPed*)
    {"_ZN35CTaskComplexFollowNodeRouteShooting18CreateFirstSubTaskEP4CPed", "_ZTV35CTaskComplexFollowNodeRouteShooting", 0}, // CTaskComplexFollowNodeRouteShooting::CreateFirstSubTask(CPed*)
    {"_ZN29CTaskComplexFollowPatrolRoute18CreateFirstSubTaskEP4CPed", "_ZTV29CTaskComplexFollowPatrolRoute", 0}, // CTaskComplexFollowPatrolRoute::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexFollowPedFootsteps18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexFollowPedFootsteps", 0}, // CTaskComplexFollowPedFootsteps::CreateFirstSubTask(CPed*)
    {"_ZN28CTaskComplexFollowPointRoute18CreateFirstSubTaskEP4CPed", "_ZTV28CTaskComplexFollowPointRoute", 0}, // CTaskComplexFollowPointRoute::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexGangFollower18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexGangFollower", 0}, // CTaskComplexGangFollower::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexGangJoinRespond18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexGangJoinRespond", 0}, // CTaskComplexGangJoinRespond::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexGetOnBoatSeat18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexGetOnBoatSeat", 0}, // CTaskComplexGetOnBoatSeat::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexGetUpAndStandStill18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexGetUpAndStandStill", 0}, // CTaskComplexGetUpAndStandStill::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexGoPickUpEntity18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexGoPickUpEntity", 0}, // CTaskComplexGoPickUpEntity::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexGoToAttractor18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexGoToAttractor", 0}, // CTaskComplexGoToAttractor::CreateFirstSubTask(CPed*)
    {"_ZN33CTaskComplexGoToBoatSteeringWheel18CreateFirstSubTaskEP4CPed", "_ZTV33CTaskComplexGoToBoatSteeringWheel", 0}, // CTaskComplexGoToBoatSteeringWheel::CreateFirstSubTask(CPed*)
    {"_ZN36CTaskComplexGoToCarDoorAndStandStill18CreateFirstSubTaskEP4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", 0}, // CTaskComplexGoToCarDoorAndStandStill::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexGoToPointAiming18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexGoToPointAiming", 0}, // CTaskComplexGoToPointAiming::CreateFirstSubTask(CPed*)
    {"_ZN34CTaskComplexGoToPointAndStandStill18CreateFirstSubTaskEP4CPed", "_ZTV34CTaskComplexGoToPointAndStandStill", 0}, // CTaskComplexGoToPointAndStandStill::CreateFirstSubTask(CPed*)
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading18CreateFirstSubTaskEP4CPed", "_ZTV51CTaskComplexGoToPointAndStandStillAndAchieveHeading", 0}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CreateFirstSubTask(CPed*)
    {"_ZN39CTaskComplexGoToPointAndStandStillTimed18CreateFirstSubTaskEP4CPed", "_ZTV39CTaskComplexGoToPointAndStandStillTimed", 0}, // CTaskComplexGoToPointAndStandStillTimed::CreateFirstSubTask(CPed*)
    {"_ZN29CTaskComplexGoToPointAnyMeans18CreateFirstSubTaskEP4CPed", "_ZTV29CTaskComplexGoToPointAnyMeans", 0}, // CTaskComplexGoToPointAnyMeans::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexGotoDoorAndOpen18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexGotoDoorAndOpen", 0}, // CTaskComplexGotoDoorAndOpen::CreateFirstSubTask(CPed*)
    {"_ZN28CTaskComplexHitByGunResponse18CreateFirstSubTaskEP4CPed", "_ZTV28CTaskComplexHitByGunResponse", 0}, // CTaskComplexHitByGunResponse::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexHitPedWithCar18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexHitPedWithCar", 0}, // CTaskComplexHitPedWithCar::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexHitResponse18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexHitResponse", 0}, // CTaskComplexHitResponse::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexInAirAndLand18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexInAirAndLand", 0}, // CTaskComplexInAirAndLand::CreateFirstSubTask(CPed*)
    {"_ZN19CTaskComplexInWater18CreateFirstSubTaskEP4CPed", "_ZTV19CTaskComplexInWater", 0}, // CTaskComplexInWater::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexInvestigateDeadPed18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexInvestigateDeadPed", 0}, // CTaskComplexInvestigateDeadPed::CreateFirstSubTask(CPed*)
    {"_ZN34CTaskComplexInvestigateDisturbance18CreateFirstSubTaskEP4CPed", "_ZTV34CTaskComplexInvestigateDisturbance", 0}, // CTaskComplexInvestigateDisturbance::CreateFirstSubTask(CPed*)
    {"_ZN16CTaskComplexJump18CreateFirstSubTaskEP4CPed", "_ZTV16CTaskComplexJump", 0}, // CTaskComplexJump::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexKillAllThreats18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexKillAllThreats", 0}, // CTaskComplexKillAllThreats::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexKillCriminal18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexKillCriminal", 0}, // CTaskComplexKillCriminal::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexKillPedFromBoat18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexKillPedFromBoat", 0}, // CTaskComplexKillPedFromBoat::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedGroupOnFoot18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedGroupOnFoot", 0}, // CTaskComplexKillPedGroupOnFoot::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexKillPedOnFoot18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexKillPedOnFoot", 0}, // CTaskComplexKillPedOnFoot::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootArmed18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedOnFootArmed", 0}, // CTaskComplexKillPedOnFootArmed::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootMelee18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedOnFootMelee", 0}, // CTaskComplexKillPedOnFootMelee::CreateFirstSubTask(CPed*)
    {"_ZN32CTaskComplexKillPedOnFootStealth18CreateFirstSubTaskEP4CPed", "_ZTV32CTaskComplexKillPedOnFootStealth", 0}, // CTaskComplexKillPedOnFootStealth::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexLeaveAnyCar18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexLeaveAnyCar", 0}, // CTaskComplexLeaveAnyCar::CreateFirstSubTask(CPed*)
    {"_ZN21CTaskComplexLeaveBoat18CreateFirstSubTaskEP4CPed", "_ZTV21CTaskComplexLeaveBoat", 0}, // CTaskComplexLeaveBoat::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexLeaveCar18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexLeaveCar", 0}, // CTaskComplexLeaveCar::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexLeaveCarAndDie18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexLeaveCarAndDie", 0}, // CTaskComplexLeaveCarAndDie::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexLeaveCarAndFlee18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexLeaveCarAndFlee", 0}, // CTaskComplexLeaveCarAndFlee::CreateFirstSubTask(CPed*)
    {"_ZN29CTaskComplexLeaveCarAndWander18CreateFirstSubTaskEP4CPed", "_ZTV29CTaskComplexLeaveCarAndWander", 0}, // CTaskComplexLeaveCarAndWander::CreateFirstSubTask(CPed*)
    {"_ZN35CTaskComplexLeaveCarAsPassengerWait18CreateFirstSubTaskEP4CPed", "_ZTV35CTaskComplexLeaveCarAsPassengerWait", 0}, // CTaskComplexLeaveCarAsPassengerWait::CreateFirstSubTask(CPed*)
    {"_ZN32CTaskComplexMedicTreatInjuredPed18CreateFirstSubTaskEP4CPed", "_ZTV32CTaskComplexMedicTreatInjuredPed", 0}, // CTaskComplexMedicTreatInjuredPed::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexMoveBackAndJump18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexMoveBackAndJump", 0}, // CTaskComplexMoveBackAndJump::CreateFirstSubTask(CPed*)
    {"_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading18CreateFirstSubTaskEP4CPed", "_ZTV49CTaskComplexObserveTrafficLightsAndAchieveHeading", 0}, // CTaskComplexObserveTrafficLightsAndAchieveHeading::CreateFirstSubTask(CPed*)
    {"_ZN18CTaskComplexOnFire18CreateFirstSubTaskEP4CPed", "_ZTV18CTaskComplexOnFire", 0}, // CTaskComplexOnFire::CreateFirstSubTask(CPed*)
    {"_ZN19CTaskComplexPartner18CreateFirstSubTaskEP4CPed", "_ZTV19CTaskComplexPartner", 0}, // CTaskComplexPartner::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexPartnerDeal18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexPartnerDeal", 0}, // CTaskComplexPartnerDeal::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexPartnerGreet18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexPartnerGreet", 0}, // CTaskComplexPartnerGreet::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexPassObject18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexPassObject", 0}, // CTaskComplexPassObject::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexPlayHandSignalAnim18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexPlayHandSignalAnim", 0}, // CTaskComplexPlayHandSignalAnim::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexPolicePursuit18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexPolicePursuit", 0}, // CTaskComplexPolicePursuit::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexPresentIDToCop18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexPresentIDToCop", 0}, // CTaskComplexPresentIDToCop::CreateFirstSubTask(CPed*)
    {"_ZN29CTaskComplexProstituteSolicit18CreateFirstSubTaskEP4CPed", "_ZTV29CTaskComplexProstituteSolicit", 0}, // CTaskComplexProstituteSolicit::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexReactToAttack18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexReactToAttack", 0}, // CTaskComplexReactToAttack::CreateFirstSubTask(CPed*)
    {"_ZN29CTaskComplexReactToGunAimedAt18CreateFirstSubTaskEP4CPed", "_ZTV29CTaskComplexReactToGunAimedAt", 0}, // CTaskComplexReactToGunAimedAt::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexRoadRage18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexRoadRage", 0}, // CTaskComplexRoadRage::CreateFirstSubTask(CPed*)
    {"_ZN32CTaskComplexScreamInCarThenLeave18CreateFirstSubTaskEP4CPed", "_ZTV32CTaskComplexScreamInCarThenLeave", 0}, // CTaskComplexScreamInCarThenLeave::CreateFirstSubTask(CPed*)
    {"_ZN36CTaskComplexSeekCoverUntilTargetDead18CreateFirstSubTaskEP4CPed", "_ZTV36CTaskComplexSeekCoverUntilTargetDead", 0}, // CTaskComplexSeekCoverUntilTargetDead::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::CreateFirstSubTask(CPed*)
    {"_ZN28CTaskComplexSeekEntityAiming18CreateFirstSubTaskEP4CPed", "_ZTV28CTaskComplexSeekEntityAiming", 0}, // CTaskComplexSeekEntityAiming::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE", 0}, // CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculatorXYOffset>::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexShuffleSeats18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexShuffleSeats", 0}, // CTaskComplexShuffleSeats::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexSignalAtPed18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexSignalAtPed", 0}, // CTaskComplexSignalAtPed::CreateFirstSubTask(CPed*)
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUp18CreateFirstSubTaskEP4CPed", "_ZTV38CTaskComplexSitDownThenIdleThenStandUp", 0}, // CTaskComplexSitDownThenIdleThenStandUp::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexSmartFleeEntity18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexSmartFleeEntity", 0}, // CTaskComplexSmartFleeEntity::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexSmartFleePoint18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexSmartFleePoint", 0}, // CTaskComplexSmartFleePoint::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexStareAtPed18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexStareAtPed", 0}, // CTaskComplexStareAtPed::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexStealCar18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexStealCar", 0}, // CTaskComplexStealCar::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexStuckInAir18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexStuckInAir", 0}, // CTaskComplexStuckInAir::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskComplexSunbathe18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskComplexSunbathe", 0}, // CTaskComplexSunbathe::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexTrackEntity18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexTrackEntity", 0}, // CTaskComplexTrackEntity::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexTreatAccident18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexTreatAccident", 0}, // CTaskComplexTreatAccident::CreateFirstSubTask(CPed*)
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoord18CreateFirstSubTaskEP4CPed", "_ZTV35CTaskComplexTurnToFaceEntityOrCoord", 0}, // CTaskComplexTurnToFaceEntityOrCoord::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexUseAttractor18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexUseAttractor", 0}, // CTaskComplexUseAttractor::CreateFirstSubTask(CPed*)
    {"_ZN31CTaskComplexUseAttractorPartner18CreateFirstSubTaskEP4CPed", "_ZTV31CTaskComplexUseAttractorPartner", 0}, // CTaskComplexUseAttractorPartner::CreateFirstSubTask(CPed*)
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractor18CreateFirstSubTaskEP4CPed", "_ZTV43CTaskComplexUseClosestFreeScriptedAttractor", 0}, // CTaskComplexUseClosestFreeScriptedAttractor::CreateFirstSubTask(CPed*)
    {"_ZN21CTaskComplexUseEffect18CreateFirstSubTaskEP4CPed", "_ZTV21CTaskComplexUseEffect", 0}, // CTaskComplexUseEffect::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexUseEntryExit18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexUseEntryExit", 0}, // CTaskComplexUseEntryExit::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexUseGoggles18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexUseGoggles", 0}, // CTaskComplexUseGoggles::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexUseMobilePhone18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexUseMobilePhone", 0}, // CTaskComplexUseMobilePhone::CreateFirstSubTask(CPed*)
    {"_ZN30CTaskComplexUsePairedAttractor18CreateFirstSubTaskEP4CPed", "_ZTV30CTaskComplexUsePairedAttractor", 0}, // CTaskComplexUsePairedAttractor::CreateFirstSubTask(CPed*)
    {"_ZN32CTaskComplexUseScriptedAttractor18CreateFirstSubTaskEP4CPed", "_ZTV32CTaskComplexUseScriptedAttractor", 0}, // CTaskComplexUseScriptedAttractor::CreateFirstSubTask(CPed*)
    {"_ZN28CTaskComplexUseScriptedBrain18CreateFirstSubTaskEP4CPed", "_ZTV28CTaskComplexUseScriptedBrain", 0}, // CTaskComplexUseScriptedBrain::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexUseSequence18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexUseSequence", 0}, // CTaskComplexUseSequence::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskComplexUseSwatRope18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskComplexUseSwatRope", 0}, // CTaskComplexUseSwatRope::CreateFirstSubTask(CPed*)
    {"_ZN26CTaskComplexUseWaterCannon18CreateFirstSubTaskEP4CPed", "_ZTV26CTaskComplexUseWaterCannon", 0}, // CTaskComplexUseWaterCannon::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexWaitAtAttractor18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexWaitAtAttractor", 0}, // CTaskComplexWaitAtAttractor::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexWaitForBackup18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexWaitForBackup", 0}, // CTaskComplexWaitForBackup::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexWaitForBus18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexWaitForBus", 0}, // CTaskComplexWaitForBus::CreateFirstSubTask(CPed*)
    {"_ZN29CTaskComplexWaitForDryWeather18CreateFirstSubTaskEP4CPed", "_ZTV29CTaskComplexWaitForDryWeather", 0}, // CTaskComplexWaitForDryWeather::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskComplexWaitForPed18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskComplexWaitForPed", 0}, // CTaskComplexWaitForPed::CreateFirstSubTask(CPed*)
    {"_ZN28CTaskComplexWalkAlongsidePed18CreateFirstSubTaskEP4CPed", "_ZTV28CTaskComplexWalkAlongsidePed", 0}, // CTaskComplexWalkAlongsidePed::CreateFirstSubTask(CPed*)
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt18CreateFirstSubTaskEP4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", 0}, // CTaskComplexWalkRoundBuildingAttempt::CreateFirstSubTask(CPed*)
    {"_ZN24CTaskComplexWalkRoundCar18CreateFirstSubTaskEP4CPed", "_ZTV24CTaskComplexWalkRoundCar", 0}, // CTaskComplexWalkRoundCar::CreateFirstSubTask(CPed*)
    {"_ZN25CTaskComplexWalkRoundFire18CreateFirstSubTaskEP4CPed", "_ZTV25CTaskComplexWalkRoundFire", 0}, // CTaskComplexWalkRoundFire::CreateFirstSubTask(CPed*)
    {"_ZN27CTaskComplexWalkRoundObject18CreateFirstSubTaskEP4CPed", "_ZTV27CTaskComplexWalkRoundObject", 0}, // CTaskComplexWalkRoundObject::CreateFirstSubTask(CPed*)
    {"_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed", "_ZTV18CTaskComplexWander", 0}, // CTaskComplexWander::CreateFirstSubTask(CPed*)
    {"_ZN21CTaskComplexWanderCop18CreateFirstSubTaskEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::CreateFirstSubTask(CPed*)
    {"_ZN28CTaskComplexWanderProstitute18CreateFirstSubTaskEP4CPed", "_ZTV28CTaskComplexWanderProstitute", 0}, // CTaskComplexWanderProstitute::CreateFirstSubTask(CPed*)
    {"_ZN18CTaskGangHasslePed18CreateFirstSubTaskEP4CPed", "_ZTV18CTaskGangHasslePed", 0}, // CTaskGangHasslePed::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskGangHassleVehicle18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskGangHassleVehicle", 0}, // CTaskGangHassleVehicle::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskGoToVehicleAndLean18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskGoToVehicleAndLean", 0}, // CTaskGoToVehicleAndLean::CreateFirstSubTask(CPed*)
    {"_ZN22CTaskInteriorBeInHouse18CreateFirstSubTaskEP4CPed", "_ZTV22CTaskInteriorBeInHouse", 0}, // CTaskInteriorBeInHouse::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskInteriorBeInOffice18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskInteriorBeInOffice", 0}, // CTaskInteriorBeInOffice::CreateFirstSubTask(CPed*)
    {"_ZN21CTaskInteriorGoToInfo18CreateFirstSubTaskEP4CPed", "_ZTV21CTaskInteriorGoToInfo", 0}, // CTaskInteriorGoToInfo::CreateFirstSubTask(CPed*)
    {"_ZN23CTaskInteriorShopKeeper18CreateFirstSubTaskEP4CPed", "_ZTV23CTaskInteriorShopKeeper", 0}, // CTaskInteriorShopKeeper::CreateFirstSubTask(CPed*)
    {"_ZN20CTaskInteriorUseInfo18CreateFirstSubTaskEP4CPed", "_ZTV20CTaskInteriorUseInfo", 0}, // CTaskInteriorUseInfo::CreateFirstSubTask(CPed*)
    {"_ZN21CTaskComplexArrestPed17CreateNextSubTaskEP4CPed", "_ZTV21CTaskComplexArrestPed", 0}, // CTaskComplexArrestPed::CreateNextSubTask(CPed*)
    {"_ZN23CTaskComplexAvoidEntity17CreateNextSubTaskEP4CPed", "_ZTV23CTaskComplexAvoidEntity", 0}, // CTaskComplexAvoidEntity::CreateNextSubTask(CPed*)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering17CreateNextSubTaskEP4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", 0}, // CTaskComplexAvoidOtherPedWhileWandering::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexBeInCouple17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexBeInCouple", 0}, // CTaskComplexBeInCouple::CreateNextSubTask(CPed*)
    {"_ZN21CTaskComplexBeInGroup17CreateNextSubTaskEP4CPed", "_ZTV21CTaskComplexBeInGroup", 0}, // CTaskComplexBeInGroup::CreateNextSubTask(CPed*)
    {"_ZN19CTaskComplexBeStill17CreateNextSubTaskEP4CPed", "_ZTV19CTaskComplexBeStill", 0}, // CTaskComplexBeStill::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexCarDrive", 0}, // CTaskComplexCarDrive::CreateNextSubTask(CPed*)
    {"_ZN31CTaskComplexCarSlowBeDraggedOut17CreateNextSubTaskEP4CPed", "_ZTV31CTaskComplexCarSlowBeDraggedOut", 0}, // CTaskComplexCarSlowBeDraggedOut::CreateNextSubTask(CPed*)
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp17CreateNextSubTaskEP4CPed", "_ZTV41CTaskComplexCarSlowBeDraggedOutAndStandUp", 0}, // CTaskComplexCarSlowBeDraggedOutAndStandUp::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexCopInCar17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexCopInCar", 0}, // CTaskComplexCopInCar::CreateNextSubTask(CPed*)
    {"_ZN42CTaskComplexCrossRoadLookAndAchieveHeading17CreateNextSubTaskEP4CPed", "_ZTV42CTaskComplexCrossRoadLookAndAchieveHeading", 0}, // CTaskComplexCrossRoadLookAndAchieveHeading::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexDestroyCar17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexDestroyCar", 0}, // CTaskComplexDestroyCar::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexDestroyCarArmed17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexDestroyCarArmed", 0}, // CTaskComplexDestroyCarArmed::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexDestroyCarMelee17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexDestroyCarMelee", 0}, // CTaskComplexDestroyCarMelee::CreateNextSubTask(CPed*)
    {"_ZN15CTaskComplexDie17CreateNextSubTaskEP4CPed", "_ZTV15CTaskComplexDie", 0}, // CTaskComplexDie::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexDieInCar17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexDieInCar", 0}, // CTaskComplexDieInCar::CreateNextSubTask(CPed*)
    {"_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp17CreateNextSubTaskEP4CPed", "_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp", 0}, // CTaskComplexDiveFromAttachedEntityAndGetUp::CreateNextSubTask(CPed*)
    {"_ZN26CTaskComplexDriveFireTruck17CreateNextSubTaskEP4CPed", "_ZTV26CTaskComplexDriveFireTruck", 0}, // CTaskComplexDriveFireTruck::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexDrivePointRoute17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexDrivePointRoute", 0}, // CTaskComplexDrivePointRoute::CreateNextSubTask(CPed*)
    {"_ZN29CTaskComplexEnterBoatAsDriver17CreateNextSubTaskEP4CPed", "_ZTV29CTaskComplexEnterBoatAsDriver", 0}, // CTaskComplexEnterBoatAsDriver::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexEnterCar17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::CreateNextSubTask(CPed*)
    {"_ZN35CTaskComplexEnterCarAsPassengerWait17CreateNextSubTaskEP4CPed", "_ZTV35CTaskComplexEnterCarAsPassengerWait", 0}, // CTaskComplexEnterCarAsPassengerWait::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexEvasiveCower17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexEvasiveCower", 0}, // CTaskComplexEvasiveCower::CreateNextSubTask(CPed*)
    {"_ZN31CTaskComplexEvasiveDiveAndGetUp17CreateNextSubTaskEP4CPed", "_ZTV31CTaskComplexEvasiveDiveAndGetUp", 0}, // CTaskComplexEvasiveDiveAndGetUp::CreateNextSubTask(CPed*)
    {"_ZN23CTaskComplexEvasiveStep17CreateNextSubTaskEP4CPed", "_ZTV23CTaskComplexEvasiveStep", 0}, // CTaskComplexEvasiveStep::CreateNextSubTask(CPed*)
    {"_ZN32CTaskComplexExtinguishFireOnFoot17CreateNextSubTaskEP4CPed", "_ZTV32CTaskComplexExtinguishFireOnFoot", 0}, // CTaskComplexExtinguishFireOnFoot::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexExtinguishFires17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexExtinguishFires", 0}, // CTaskComplexExtinguishFires::CreateNextSubTask(CPed*)
    {"_ZN18CTaskComplexFacial17CreateNextSubTaskEP4CPed", "_ZTV18CTaskComplexFacial", 0}, // CTaskComplexFacial::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexFallAndGetUp17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexFallAndGetUp", 0}, // CTaskComplexFallAndGetUp::CreateNextSubTask(CPed*)
    {"_ZN23CTaskComplexFallToDeath17CreateNextSubTaskEP4CPed", "_ZTV23CTaskComplexFallToDeath", 0}, // CTaskComplexFallToDeath::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexFleeAnyMeans17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexFleeAnyMeans", 0}, // CTaskComplexFleeAnyMeans::CreateNextSubTask(CPed*)
    {"_ZN21CTaskComplexFleePoint17CreateNextSubTaskEP4CPed", "_ZTV21CTaskComplexFleePoint", 0}, // CTaskComplexFleePoint::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexFleeShooting17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexFleeShooting", 0}, // CTaskComplexFleeShooting::CreateNextSubTask(CPed*)
    {"_ZN32CTaskComplexFollowLeaderAnyMeans17CreateNextSubTaskEP4CPed", "_ZTV32CTaskComplexFollowLeaderAnyMeans", 0}, // CTaskComplexFollowLeaderAnyMeans::CreateNextSubTask(CPed*)
    {"_ZN35CTaskComplexFollowLeaderInFormation17CreateNextSubTaskEP4CPed", "_ZTV35CTaskComplexFollowLeaderInFormation", 0}, // CTaskComplexFollowLeaderInFormation::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexFollowNodeRoute17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexFollowNodeRoute", 0}, // CTaskComplexFollowNodeRoute::CreateNextSubTask(CPed*)
    {"_ZN35CTaskComplexFollowNodeRouteShooting17CreateNextSubTaskEP4CPed", "_ZTV35CTaskComplexFollowNodeRouteShooting", 0}, // CTaskComplexFollowNodeRouteShooting::CreateNextSubTask(CPed*)
    {"_ZN29CTaskComplexFollowPatrolRoute17CreateNextSubTaskEP4CPed", "_ZTV29CTaskComplexFollowPatrolRoute", 0}, // CTaskComplexFollowPatrolRoute::CreateNextSubTask(CPed*)
    {"_ZN30CTaskComplexFollowPedFootsteps17CreateNextSubTaskEP4CPed", "_ZTV30CTaskComplexFollowPedFootsteps", 0}, // CTaskComplexFollowPedFootsteps::CreateNextSubTask(CPed*)
    {"_ZN28CTaskComplexFollowPointRoute17CreateNextSubTaskEP4CPed", "_ZTV28CTaskComplexFollowPointRoute", 0}, // CTaskComplexFollowPointRoute::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexGangFollower17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexGangFollower", 0}, // CTaskComplexGangFollower::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexGangJoinRespond17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexGangJoinRespond", 0}, // CTaskComplexGangJoinRespond::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexGangLeader17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexGangLeader", 0}, // CTaskComplexGangLeader::CreateNextSubTask(CPed*)
    {"_ZN30CTaskComplexGetUpAndStandStill17CreateNextSubTaskEP4CPed", "_ZTV30CTaskComplexGetUpAndStandStill", 0}, // CTaskComplexGetUpAndStandStill::CreateNextSubTask(CPed*)
    {"_ZN26CTaskComplexGoPickUpEntity17CreateNextSubTaskEP4CPed", "_ZTV26CTaskComplexGoPickUpEntity", 0}, // CTaskComplexGoPickUpEntity::CreateNextSubTask(CPed*)
    {"_ZN25CTaskComplexGoToAttractor17CreateNextSubTaskEP4CPed", "_ZTV25CTaskComplexGoToAttractor", 0}, // CTaskComplexGoToAttractor::CreateNextSubTask(CPed*)
    {"_ZN36CTaskComplexGoToCarDoorAndStandStill17CreateNextSubTaskEP4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", 0}, // CTaskComplexGoToCarDoorAndStandStill::CreateNextSubTask(CPed*)
    {"_ZN34CTaskComplexGoToPointAndStandStill17CreateNextSubTaskEP4CPed", "_ZTV34CTaskComplexGoToPointAndStandStill", 0}, // CTaskComplexGoToPointAndStandStill::CreateNextSubTask(CPed*)
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading17CreateNextSubTaskEP4CPed", "_ZTV51CTaskComplexGoToPointAndStandStillAndAchieveHeading", 0}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CreateNextSubTask(CPed*)
    {"_ZN29CTaskComplexGoToPointAnyMeans17CreateNextSubTaskEP4CPed", "_ZTV29CTaskComplexGoToPointAnyMeans", 0}, // CTaskComplexGoToPointAnyMeans::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexGotoDoorAndOpen17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexGotoDoorAndOpen", 0}, // CTaskComplexGotoDoorAndOpen::CreateNextSubTask(CPed*)
    {"_ZN25CTaskComplexHitPedWithCar17CreateNextSubTaskEP4CPed", "_ZTV25CTaskComplexHitPedWithCar", 0}, // CTaskComplexHitPedWithCar::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexInAirAndLand17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexInAirAndLand", 0}, // CTaskComplexInAirAndLand::CreateNextSubTask(CPed*)
    {"_ZN19CTaskComplexInWater17CreateNextSubTaskEP4CPed", "_ZTV19CTaskComplexInWater", 0}, // CTaskComplexInWater::CreateNextSubTask(CPed*)
    {"_ZN30CTaskComplexInvestigateDeadPed17CreateNextSubTaskEP4CPed", "_ZTV30CTaskComplexInvestigateDeadPed", 0}, // CTaskComplexInvestigateDeadPed::CreateNextSubTask(CPed*)
    {"_ZN34CTaskComplexInvestigateDisturbance17CreateNextSubTaskEP4CPed", "_ZTV34CTaskComplexInvestigateDisturbance", 0}, // CTaskComplexInvestigateDisturbance::CreateNextSubTask(CPed*)
    {"_ZN16CTaskComplexJump17CreateNextSubTaskEP4CPed", "_ZTV16CTaskComplexJump", 0}, // CTaskComplexJump::CreateNextSubTask(CPed*)
    {"_ZN26CTaskComplexKillAllThreats17CreateNextSubTaskEP4CPed", "_ZTV26CTaskComplexKillAllThreats", 0}, // CTaskComplexKillAllThreats::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexKillCriminal17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexKillCriminal", 0}, // CTaskComplexKillCriminal::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexKillPedFromBoat17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexKillPedFromBoat", 0}, // CTaskComplexKillPedFromBoat::CreateNextSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedGroupOnFoot17CreateNextSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedGroupOnFoot", 0}, // CTaskComplexKillPedGroupOnFoot::CreateNextSubTask(CPed*)
    {"_ZN25CTaskComplexKillPedOnFoot17CreateNextSubTaskEP4CPed", "_ZTV25CTaskComplexKillPedOnFoot", 0}, // CTaskComplexKillPedOnFoot::CreateNextSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootArmed17CreateNextSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedOnFootArmed", 0}, // CTaskComplexKillPedOnFootArmed::CreateNextSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootMelee17CreateNextSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedOnFootMelee", 0}, // CTaskComplexKillPedOnFootMelee::CreateNextSubTask(CPed*)
    {"_ZN32CTaskComplexKillPedOnFootStealth17CreateNextSubTaskEP4CPed", "_ZTV32CTaskComplexKillPedOnFootStealth", 0}, // CTaskComplexKillPedOnFootStealth::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexLeaveCar17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexLeaveCar", 0}, // CTaskComplexLeaveCar::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexLeaveCarAndFlee17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexLeaveCarAndFlee", 0}, // CTaskComplexLeaveCarAndFlee::CreateNextSubTask(CPed*)
    {"_ZN29CTaskComplexLeaveCarAndWander17CreateNextSubTaskEP4CPed", "_ZTV29CTaskComplexLeaveCarAndWander", 0}, // CTaskComplexLeaveCarAndWander::CreateNextSubTask(CPed*)
    {"_ZN35CTaskComplexLeaveCarAsPassengerWait17CreateNextSubTaskEP4CPed", "_ZTV35CTaskComplexLeaveCarAsPassengerWait", 0}, // CTaskComplexLeaveCarAsPassengerWait::CreateNextSubTask(CPed*)
    {"_ZN32CTaskComplexMedicTreatInjuredPed17CreateNextSubTaskEP4CPed", "_ZTV32CTaskComplexMedicTreatInjuredPed", 0}, // CTaskComplexMedicTreatInjuredPed::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexMoveBackAndJump17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexMoveBackAndJump", 0}, // CTaskComplexMoveBackAndJump::CreateNextSubTask(CPed*)
    {"_ZN32CTaskComplexObserveTrafficLights17CreateNextSubTaskEP4CPed", "_ZTV32CTaskComplexObserveTrafficLights", 0}, // CTaskComplexObserveTrafficLights::CreateNextSubTask(CPed*)
    {"_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading17CreateNextSubTaskEP4CPed", "_ZTV49CTaskComplexObserveTrafficLightsAndAchieveHeading", 0}, // CTaskComplexObserveTrafficLightsAndAchieveHeading::CreateNextSubTask(CPed*)
    {"_ZN19CTaskComplexPartner17CreateNextSubTaskEP4CPed", "_ZTV19CTaskComplexPartner", 0}, // CTaskComplexPartner::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexPassObject17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexPassObject", 0}, // CTaskComplexPassObject::CreateNextSubTask(CPed*)
    {"_ZN26CTaskComplexPresentIDToCop17CreateNextSubTaskEP4CPed", "_ZTV26CTaskComplexPresentIDToCop", 0}, // CTaskComplexPresentIDToCop::CreateNextSubTask(CPed*)
    {"_ZN29CTaskComplexProstituteSolicit17CreateNextSubTaskEP4CPed", "_ZTV29CTaskComplexProstituteSolicit", 0}, // CTaskComplexProstituteSolicit::CreateNextSubTask(CPed*)
    {"_ZN29CTaskComplexReactToGunAimedAt17CreateNextSubTaskEP4CPed", "_ZTV29CTaskComplexReactToGunAimedAt", 0}, // CTaskComplexReactToGunAimedAt::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexRoadRage17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexRoadRage", 0}, // CTaskComplexRoadRage::CreateNextSubTask(CPed*)
    {"_ZN32CTaskComplexScreamInCarThenLeave17CreateNextSubTaskEP4CPed", "_ZTV32CTaskComplexScreamInCarThenLeave", 0}, // CTaskComplexScreamInCarThenLeave::CreateNextSubTask(CPed*)
    {"_ZN36CTaskComplexSeekCoverUntilTargetDead17CreateNextSubTaskEP4CPed", "_ZTV36CTaskComplexSeekCoverUntilTargetDead", 0}, // CTaskComplexSeekCoverUntilTargetDead::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::CreateNextSubTask(CPed*)
    {"_ZN28CTaskComplexSeekEntityAiming17CreateNextSubTaskEP4CPed", "_ZTV28CTaskComplexSeekEntityAiming", 0}, // CTaskComplexSeekEntityAiming::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexShuffleSeats17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexShuffleSeats", 0}, // CTaskComplexShuffleSeats::CreateNextSubTask(CPed*)
    {"_ZN23CTaskComplexSignalAtPed17CreateNextSubTaskEP4CPed", "_ZTV23CTaskComplexSignalAtPed", 0}, // CTaskComplexSignalAtPed::CreateNextSubTask(CPed*)
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUp17CreateNextSubTaskEP4CPed", "_ZTV38CTaskComplexSitDownThenIdleThenStandUp", 0}, // CTaskComplexSitDownThenIdleThenStandUp::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexSmartFleeEntity17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexSmartFleeEntity", 0}, // CTaskComplexSmartFleeEntity::CreateNextSubTask(CPed*)
    {"_ZN26CTaskComplexSmartFleePoint17CreateNextSubTaskEP4CPed", "_ZTV26CTaskComplexSmartFleePoint", 0}, // CTaskComplexSmartFleePoint::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexStareAtPed17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexStareAtPed", 0}, // CTaskComplexStareAtPed::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexStealCar17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexStealCar", 0}, // CTaskComplexStealCar::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexStuckInAir17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexStuckInAir", 0}, // CTaskComplexStuckInAir::CreateNextSubTask(CPed*)
    {"_ZN20CTaskComplexSunbathe17CreateNextSubTaskEP4CPed", "_ZTV20CTaskComplexSunbathe", 0}, // CTaskComplexSunbathe::CreateNextSubTask(CPed*)
    {"_ZN23CTaskComplexTrackEntity17CreateNextSubTaskEP4CPed", "_ZTV23CTaskComplexTrackEntity", 0}, // CTaskComplexTrackEntity::CreateNextSubTask(CPed*)
    {"_ZN25CTaskComplexTreatAccident17CreateNextSubTaskEP4CPed", "_ZTV25CTaskComplexTreatAccident", 0}, // CTaskComplexTreatAccident::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexUseAttractor17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexUseAttractor", 0}, // CTaskComplexUseAttractor::CreateNextSubTask(CPed*)
    {"_ZN21CTaskComplexUseEffect17CreateNextSubTaskEP4CPed", "_ZTV21CTaskComplexUseEffect", 0}, // CTaskComplexUseEffect::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexUseEntryExit17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexUseEntryExit", 0}, // CTaskComplexUseEntryExit::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexUseGoggles17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexUseGoggles", 0}, // CTaskComplexUseGoggles::CreateNextSubTask(CPed*)
    {"_ZN26CTaskComplexUseMobilePhone17CreateNextSubTaskEP4CPed", "_ZTV26CTaskComplexUseMobilePhone", 0}, // CTaskComplexUseMobilePhone::CreateNextSubTask(CPed*)
    {"_ZN30CTaskComplexUsePairedAttractor17CreateNextSubTaskEP4CPed", "_ZTV30CTaskComplexUsePairedAttractor", 0}, // CTaskComplexUsePairedAttractor::CreateNextSubTask(CPed*)
    {"_ZN28CTaskComplexUseScriptedBrain17CreateNextSubTaskEP4CPed", "_ZTV28CTaskComplexUseScriptedBrain", 0}, // CTaskComplexUseScriptedBrain::CreateNextSubTask(CPed*)
    {"_ZN23CTaskComplexUseSequence17CreateNextSubTaskEP4CPed", "_ZTV23CTaskComplexUseSequence", 0}, // CTaskComplexUseSequence::CreateNextSubTask(CPed*)
    {"_ZN23CTaskComplexUseSwatRope17CreateNextSubTaskEP4CPed", "_ZTV23CTaskComplexUseSwatRope", 0}, // CTaskComplexUseSwatRope::CreateNextSubTask(CPed*)
    {"_ZN25CTaskComplexWaitForBackup17CreateNextSubTaskEP4CPed", "_ZTV25CTaskComplexWaitForBackup", 0}, // CTaskComplexWaitForBackup::CreateNextSubTask(CPed*)
    {"_ZN22CTaskComplexWaitForBus17CreateNextSubTaskEP4CPed", "_ZTV22CTaskComplexWaitForBus", 0}, // CTaskComplexWaitForBus::CreateNextSubTask(CPed*)
    {"_ZN29CTaskComplexWaitForDryWeather17CreateNextSubTaskEP4CPed", "_ZTV29CTaskComplexWaitForDryWeather", 0}, // CTaskComplexWaitForDryWeather::CreateNextSubTask(CPed*)
    {"_ZN28CTaskComplexWalkAlongsidePed17CreateNextSubTaskEP4CPed", "_ZTV28CTaskComplexWalkAlongsidePed", 0}, // CTaskComplexWalkAlongsidePed::CreateNextSubTask(CPed*)
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt17CreateNextSubTaskEP4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", 0}, // CTaskComplexWalkRoundBuildingAttempt::CreateNextSubTask(CPed*)
    {"_ZN24CTaskComplexWalkRoundCar17CreateNextSubTaskEP4CPed", "_ZTV24CTaskComplexWalkRoundCar", 0}, // CTaskComplexWalkRoundCar::CreateNextSubTask(CPed*)
    {"_ZN27CTaskComplexWalkRoundObject17CreateNextSubTaskEP4CPed", "_ZTV27CTaskComplexWalkRoundObject", 0}, // CTaskComplexWalkRoundObject::CreateNextSubTask(CPed*)
    {"_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed", "_ZTV18CTaskComplexWander", 0}, // CTaskComplexWander::CreateNextSubTask(CPed*)
    {"_ZN21CTaskComplexWanderCop17CreateNextSubTaskEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::CreateNextSubTask(CPed*)
    {"_ZN18CTaskGangHasslePed17CreateNextSubTaskEP4CPed", "_ZTV18CTaskGangHasslePed", 0}, // CTaskGangHasslePed::CreateNextSubTask(CPed*)
    {"_ZN22CTaskGangHassleVehicle17CreateNextSubTaskEP4CPed", "_ZTV22CTaskGangHassleVehicle", 0}, // CTaskGangHassleVehicle::CreateNextSubTask(CPed*)
    {"_ZN23CTaskGoToVehicleAndLean17CreateNextSubTaskEP4CPed", "_ZTV23CTaskGoToVehicleAndLean", 0}, // CTaskGoToVehicleAndLean::CreateNextSubTask(CPed*)
    {"_ZN22CTaskInteriorBeInHouse17CreateNextSubTaskEP4CPed", "_ZTV22CTaskInteriorBeInHouse", 0}, // CTaskInteriorBeInHouse::CreateNextSubTask(CPed*)
    {"_ZN23CTaskInteriorBeInOffice17CreateNextSubTaskEP4CPed", "_ZTV23CTaskInteriorBeInOffice", 0}, // CTaskInteriorBeInOffice::CreateNextSubTask(CPed*)
    {"_ZN21CTaskInteriorGoToInfo17CreateNextSubTaskEP4CPed", "_ZTV21CTaskInteriorGoToInfo", 0}, // CTaskInteriorGoToInfo::CreateNextSubTask(CPed*)
    {"_ZN23CTaskInteriorShopKeeper17CreateNextSubTaskEP4CPed", "_ZTV23CTaskInteriorShopKeeper", 0}, // CTaskInteriorShopKeeper::CreateNextSubTask(CPed*)
    {"_ZN20CTaskInteriorUseInfo17CreateNextSubTaskEP4CPed", "_ZTV20CTaskInteriorUseInfo", 0}, // CTaskInteriorUseInfo::CreateNextSubTask(CPed*)
    {"_ZN21CTaskComplexArrestPed14ControlSubTaskEP4CPed", "_ZTV21CTaskComplexArrestPed", 0}, // CTaskComplexArrestPed::ControlSubTask(CPed*)
    {"_ZN23CTaskComplexAvoidEntity14ControlSubTaskEP4CPed", "_ZTV23CTaskComplexAvoidEntity", 0}, // CTaskComplexAvoidEntity::ControlSubTask(CPed*)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering14ControlSubTaskEP4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", 0}, // CTaskComplexAvoidOtherPedWhileWandering::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexBeInCouple14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexBeInCouple", 0}, // CTaskComplexBeInCouple::ControlSubTask(CPed*)
    {"_ZN21CTaskComplexBeInGroup14ControlSubTaskEP4CPed", "_ZTV21CTaskComplexBeInGroup", 0}, // CTaskComplexBeInGroup::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexCarDrive", 0}, // CTaskComplexCarDrive::ControlSubTask(CPed*)
    {"_ZN16CTaskComplexChat14ControlSubTaskEP4CPed", "_ZTV16CTaskComplexChat", 0}, // CTaskComplexChat::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexCopInCar14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexCopInCar", 0}, // CTaskComplexCopInCar::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexDestroyCar14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexDestroyCar", 0}, // CTaskComplexDestroyCar::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexDestroyCarArmed14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexDestroyCarArmed", 0}, // CTaskComplexDestroyCarArmed::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexDestroyCarMelee14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexDestroyCarMelee", 0}, // CTaskComplexDestroyCarMelee::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexDieInCar14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexDieInCar", 0}, // CTaskComplexDieInCar::ControlSubTask(CPed*)
    {"_ZN26CTaskComplexDragPedFromCar14ControlSubTaskEP4CPed", "_ZTV26CTaskComplexDragPedFromCar", 0}, // CTaskComplexDragPedFromCar::ControlSubTask(CPed*)
    {"_ZN26CTaskComplexDriveFireTruck14ControlSubTaskEP4CPed", "_ZTV26CTaskComplexDriveFireTruck", 0}, // CTaskComplexDriveFireTruck::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexEnterCar14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::ControlSubTask(CPed*)
    {"_ZN33CTaskComplexEnterCarAsDriverTimed14ControlSubTaskEP4CPed", "_ZTV33CTaskComplexEnterCarAsDriverTimed", 0}, // CTaskComplexEnterCarAsDriverTimed::ControlSubTask(CPed*)
    {"_ZN36CTaskComplexEnterCarAsPassengerTimed14ControlSubTaskEP4CPed", "_ZTV36CTaskComplexEnterCarAsPassengerTimed", 0}, // CTaskComplexEnterCarAsPassengerTimed::ControlSubTask(CPed*)
    {"_ZN35CTaskComplexEnterCarAsPassengerWait14ControlSubTaskEP4CPed", "_ZTV35CTaskComplexEnterCarAsPassengerWait", 0}, // CTaskComplexEnterCarAsPassengerWait::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexExtinguishFires14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexExtinguishFires", 0}, // CTaskComplexExtinguishFires::ControlSubTask(CPed*)
    {"_ZN18CTaskComplexFacial14ControlSubTaskEP4CPed", "_ZTV18CTaskComplexFacial", 0}, // CTaskComplexFacial::ControlSubTask(CPed*)
    {"_ZN23CTaskComplexFallToDeath14ControlSubTaskEP4CPed", "_ZTV23CTaskComplexFallToDeath", 0}, // CTaskComplexFallToDeath::ControlSubTask(CPed*)
    {"_ZN24CTaskComplexFleeAnyMeans14ControlSubTaskEP4CPed", "_ZTV24CTaskComplexFleeAnyMeans", 0}, // CTaskComplexFleeAnyMeans::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexFleeEntity14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexFleeEntity", 0}, // CTaskComplexFleeEntity::ControlSubTask(CPed*)
    {"_ZN21CTaskComplexFleePoint14ControlSubTaskEP4CPed", "_ZTV21CTaskComplexFleePoint", 0}, // CTaskComplexFleePoint::ControlSubTask(CPed*)
    {"_ZN24CTaskComplexFleeShooting14ControlSubTaskEP4CPed", "_ZTV24CTaskComplexFleeShooting", 0}, // CTaskComplexFleeShooting::ControlSubTask(CPed*)
    {"_ZN32CTaskComplexFollowLeaderAnyMeans14ControlSubTaskEP4CPed", "_ZTV32CTaskComplexFollowLeaderAnyMeans", 0}, // CTaskComplexFollowLeaderAnyMeans::ControlSubTask(CPed*)
    {"_ZN35CTaskComplexFollowLeaderInFormation14ControlSubTaskEP4CPed", "_ZTV35CTaskComplexFollowLeaderInFormation", 0}, // CTaskComplexFollowLeaderInFormation::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexFollowNodeRoute14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexFollowNodeRoute", 0}, // CTaskComplexFollowNodeRoute::ControlSubTask(CPed*)
    {"_ZN35CTaskComplexFollowNodeRouteShooting14ControlSubTaskEP4CPed", "_ZTV35CTaskComplexFollowNodeRouteShooting", 0}, // CTaskComplexFollowNodeRouteShooting::ControlSubTask(CPed*)
    {"_ZN29CTaskComplexFollowPatrolRoute14ControlSubTaskEP4CPed", "_ZTV29CTaskComplexFollowPatrolRoute", 0}, // CTaskComplexFollowPatrolRoute::ControlSubTask(CPed*)
    {"_ZN30CTaskComplexFollowPedFootsteps14ControlSubTaskEP4CPed", "_ZTV30CTaskComplexFollowPedFootsteps", 0}, // CTaskComplexFollowPedFootsteps::ControlSubTask(CPed*)
    {"_ZN28CTaskComplexFollowPointRoute14ControlSubTaskEP4CPed", "_ZTV28CTaskComplexFollowPointRoute", 0}, // CTaskComplexFollowPointRoute::ControlSubTask(CPed*)
    {"_ZN24CTaskComplexGangFollower14ControlSubTaskEP4CPed", "_ZTV24CTaskComplexGangFollower", 0}, // CTaskComplexGangFollower::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexGangJoinRespond14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexGangJoinRespond", 0}, // CTaskComplexGangJoinRespond::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexGangLeader14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexGangLeader", 0}, // CTaskComplexGangLeader::ControlSubTask(CPed*)
    {"_ZN26CTaskComplexGoPickUpEntity14ControlSubTaskEP4CPed", "_ZTV26CTaskComplexGoPickUpEntity", 0}, // CTaskComplexGoPickUpEntity::ControlSubTask(CPed*)
    {"_ZN33CTaskComplexGoToBoatSteeringWheel14ControlSubTaskEP4CPed", "_ZTV33CTaskComplexGoToBoatSteeringWheel", 0}, // CTaskComplexGoToBoatSteeringWheel::ControlSubTask(CPed*)
    {"_ZN36CTaskComplexGoToCarDoorAndStandStill14ControlSubTaskEP4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", 0}, // CTaskComplexGoToCarDoorAndStandStill::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexGoToPointAiming14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexGoToPointAiming", 0}, // CTaskComplexGoToPointAiming::ControlSubTask(CPed*)
    {"_ZN34CTaskComplexGoToPointAndStandStill14ControlSubTaskEP4CPed", "_ZTV34CTaskComplexGoToPointAndStandStill", 0}, // CTaskComplexGoToPointAndStandStill::ControlSubTask(CPed*)
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading14ControlSubTaskEP4CPed", "_ZTV51CTaskComplexGoToPointAndStandStillAndAchieveHeading", 0}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::ControlSubTask(CPed*)
    {"_ZN39CTaskComplexGoToPointAndStandStillTimed14ControlSubTaskEP4CPed", "_ZTV39CTaskComplexGoToPointAndStandStillTimed", 0}, // CTaskComplexGoToPointAndStandStillTimed::ControlSubTask(CPed*)
    {"_ZN29CTaskComplexGoToPointAnyMeans14ControlSubTaskEP4CPed", "_ZTV29CTaskComplexGoToPointAnyMeans", 0}, // CTaskComplexGoToPointAnyMeans::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexGotoDoorAndOpen14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexGotoDoorAndOpen", 0}, // CTaskComplexGotoDoorAndOpen::ControlSubTask(CPed*)
    {"_ZN24CTaskComplexInAirAndLand14ControlSubTaskEP4CPed", "_ZTV24CTaskComplexInAirAndLand", 0}, // CTaskComplexInAirAndLand::ControlSubTask(CPed*)
    {"_ZN30CTaskComplexInvestigateDeadPed14ControlSubTaskEP4CPed", "_ZTV30CTaskComplexInvestigateDeadPed", 0}, // CTaskComplexInvestigateDeadPed::ControlSubTask(CPed*)
    {"_ZN24CTaskComplexKillCriminal14ControlSubTaskEP4CPed", "_ZTV24CTaskComplexKillCriminal", 0}, // CTaskComplexKillCriminal::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexKillPedFromBoat14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexKillPedFromBoat", 0}, // CTaskComplexKillPedFromBoat::ControlSubTask(CPed*)
    {"_ZN25CTaskComplexKillPedOnFoot14ControlSubTaskEP4CPed", "_ZTV25CTaskComplexKillPedOnFoot", 0}, // CTaskComplexKillPedOnFoot::ControlSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootArmed14ControlSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedOnFootArmed", 0}, // CTaskComplexKillPedOnFootArmed::ControlSubTask(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootMelee14ControlSubTaskEP4CPed", "_ZTV30CTaskComplexKillPedOnFootMelee", 0}, // CTaskComplexKillPedOnFootMelee::ControlSubTask(CPed*)
    {"_ZN32CTaskComplexKillPedOnFootStealth14ControlSubTaskEP4CPed", "_ZTV32CTaskComplexKillPedOnFootStealth", 0}, // CTaskComplexKillPedOnFootStealth::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexLeaveCar14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexLeaveCar", 0}, // CTaskComplexLeaveCar::ControlSubTask(CPed*)
    {"_ZN35CTaskComplexLeaveCarAsPassengerWait14ControlSubTaskEP4CPed", "_ZTV35CTaskComplexLeaveCarAsPassengerWait", 0}, // CTaskComplexLeaveCarAsPassengerWait::ControlSubTask(CPed*)
    {"_ZN32CTaskComplexMedicTreatInjuredPed14ControlSubTaskEP4CPed", "_ZTV32CTaskComplexMedicTreatInjuredPed", 0}, // CTaskComplexMedicTreatInjuredPed::ControlSubTask(CPed*)
    {"_ZN32CTaskComplexObserveTrafficLights14ControlSubTaskEP4CPed", "_ZTV32CTaskComplexObserveTrafficLights", 0}, // CTaskComplexObserveTrafficLights::ControlSubTask(CPed*)
    {"_ZN18CTaskComplexOnFire14ControlSubTaskEP4CPed", "_ZTV18CTaskComplexOnFire", 0}, // CTaskComplexOnFire::ControlSubTask(CPed*)
    {"_ZN19CTaskComplexPartner14ControlSubTaskEP4CPed", "_ZTV19CTaskComplexPartner", 0}, // CTaskComplexPartner::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexPassObject14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexPassObject", 0}, // CTaskComplexPassObject::ControlSubTask(CPed*)
    {"_ZN30CTaskComplexPlayHandSignalAnim14ControlSubTaskEP4CPed", "_ZTV30CTaskComplexPlayHandSignalAnim", 0}, // CTaskComplexPlayHandSignalAnim::ControlSubTask(CPed*)
    {"_ZN25CTaskComplexPolicePursuit14ControlSubTaskEP4CPed", "_ZTV25CTaskComplexPolicePursuit", 0}, // CTaskComplexPolicePursuit::ControlSubTask(CPed*)
    {"_ZN29CTaskComplexProstituteSolicit14ControlSubTaskEP4CPed", "_ZTV29CTaskComplexProstituteSolicit", 0}, // CTaskComplexProstituteSolicit::ControlSubTask(CPed*)
    {"_ZN25CTaskComplexReactToAttack14ControlSubTaskEP4CPed", "_ZTV25CTaskComplexReactToAttack", 0}, // CTaskComplexReactToAttack::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexRoadRage14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexRoadRage", 0}, // CTaskComplexRoadRage::ControlSubTask(CPed*)
    {"_ZN32CTaskComplexScreamInCarThenLeave14ControlSubTaskEP4CPed", "_ZTV32CTaskComplexScreamInCarThenLeave", 0}, // CTaskComplexScreamInCarThenLeave::ControlSubTask(CPed*)
    {"_ZN36CTaskComplexSeekCoverUntilTargetDead14ControlSubTaskEP4CPed", "_ZTV36CTaskComplexSeekCoverUntilTargetDead", 0}, // CTaskComplexSeekCoverUntilTargetDead::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::ControlSubTask(CPed*)
    {"_ZN28CTaskComplexSeekEntityAiming14ControlSubTaskEP4CPed", "_ZTV28CTaskComplexSeekEntityAiming", 0}, // CTaskComplexSeekEntityAiming::ControlSubTask(CPed*)
    {"_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed", "_ZTV30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE", 0}, // CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculatorXYOffset>::ControlSubTask(CPed*)
    {"_ZN24CTaskComplexShuffleSeats14ControlSubTaskEP4CPed", "_ZTV24CTaskComplexShuffleSeats", 0}, // CTaskComplexShuffleSeats::ControlSubTask(CPed*)
    {"_ZN23CTaskComplexSignalAtPed14ControlSubTaskEP4CPed", "_ZTV23CTaskComplexSignalAtPed", 0}, // CTaskComplexSignalAtPed::ControlSubTask(CPed*)
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUp14ControlSubTaskEP4CPed", "_ZTV38CTaskComplexSitDownThenIdleThenStandUp", 0}, // CTaskComplexSitDownThenIdleThenStandUp::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexSmartFleeEntity14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexSmartFleeEntity", 0}, // CTaskComplexSmartFleeEntity::ControlSubTask(CPed*)
    {"_ZN26CTaskComplexSmartFleePoint14ControlSubTaskEP4CPed", "_ZTV26CTaskComplexSmartFleePoint", 0}, // CTaskComplexSmartFleePoint::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexStareAtPed14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexStareAtPed", 0}, // CTaskComplexStareAtPed::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexStealCar14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexStealCar", 0}, // CTaskComplexStealCar::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexStuckInAir14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexStuckInAir", 0}, // CTaskComplexStuckInAir::ControlSubTask(CPed*)
    {"_ZN20CTaskComplexSunbathe14ControlSubTaskEP4CPed", "_ZTV20CTaskComplexSunbathe", 0}, // CTaskComplexSunbathe::ControlSubTask(CPed*)
    {"_ZN23CTaskComplexTrackEntity14ControlSubTaskEP4CPed", "_ZTV23CTaskComplexTrackEntity", 0}, // CTaskComplexTrackEntity::ControlSubTask(CPed*)
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoord14ControlSubTaskEP4CPed", "_ZTV35CTaskComplexTurnToFaceEntityOrCoord", 0}, // CTaskComplexTurnToFaceEntityOrCoord::ControlSubTask(CPed*)
    {"_ZN21CTaskComplexUseEffect14ControlSubTaskEP4CPed", "_ZTV21CTaskComplexUseEffect", 0}, // CTaskComplexUseEffect::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexUseGoggles14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexUseGoggles", 0}, // CTaskComplexUseGoggles::ControlSubTask(CPed*)
    {"_ZN26CTaskComplexUseMobilePhone14ControlSubTaskEP4CPed", "_ZTV26CTaskComplexUseMobilePhone", 0}, // CTaskComplexUseMobilePhone::ControlSubTask(CPed*)
    {"_ZN30CTaskComplexUsePairedAttractor14ControlSubTaskEP4CPed", "_ZTV30CTaskComplexUsePairedAttractor", 0}, // CTaskComplexUsePairedAttractor::ControlSubTask(CPed*)
    {"_ZN28CTaskComplexUseScriptedBrain14ControlSubTaskEP4CPed", "_ZTV28CTaskComplexUseScriptedBrain", 0}, // CTaskComplexUseScriptedBrain::ControlSubTask(CPed*)
    {"_ZN23CTaskComplexUseSwatRope14ControlSubTaskEP4CPed", "_ZTV23CTaskComplexUseSwatRope", 0}, // CTaskComplexUseSwatRope::ControlSubTask(CPed*)
    {"_ZN26CTaskComplexUseWaterCannon14ControlSubTaskEP4CPed", "_ZTV26CTaskComplexUseWaterCannon", 0}, // CTaskComplexUseWaterCannon::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexWaitForPed14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexWaitForPed", 0}, // CTaskComplexWaitForPed::ControlSubTask(CPed*)
    {"_ZN28CTaskComplexWalkAlongsidePed14ControlSubTaskEP4CPed", "_ZTV28CTaskComplexWalkAlongsidePed", 0}, // CTaskComplexWalkAlongsidePed::ControlSubTask(CPed*)
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt14ControlSubTaskEP4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", 0}, // CTaskComplexWalkRoundBuildingAttempt::ControlSubTask(CPed*)
    {"_ZN24CTaskComplexWalkRoundCar14ControlSubTaskEP4CPed", "_ZTV24CTaskComplexWalkRoundCar", 0}, // CTaskComplexWalkRoundCar::ControlSubTask(CPed*)
    {"_ZN25CTaskComplexWalkRoundFire14ControlSubTaskEP4CPed", "_ZTV25CTaskComplexWalkRoundFire", 0}, // CTaskComplexWalkRoundFire::ControlSubTask(CPed*)
    {"_ZN27CTaskComplexWalkRoundObject14ControlSubTaskEP4CPed", "_ZTV27CTaskComplexWalkRoundObject", 0}, // CTaskComplexWalkRoundObject::ControlSubTask(CPed*)
    {"_ZN18CTaskComplexWander14ControlSubTaskEP4CPed", "_ZTV18CTaskComplexWander", 0}, // CTaskComplexWander::ControlSubTask(CPed*)
    {"_ZN21CTaskComplexWanderCop14ControlSubTaskEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::ControlSubTask(CPed*)
    {"_ZN22CTaskComplexWanderFlee14ControlSubTaskEP4CPed", "_ZTV22CTaskComplexWanderFlee", 0}, // CTaskComplexWanderFlee::ControlSubTask(CPed*)
    {"_ZN18CTaskGangHasslePed14ControlSubTaskEP4CPed", "_ZTV18CTaskGangHasslePed", 0}, // CTaskGangHasslePed::ControlSubTask(CPed*)
    {"_ZN22CTaskGangHassleVehicle14ControlSubTaskEP4CPed", "_ZTV22CTaskGangHassleVehicle", 0}, // CTaskGangHassleVehicle::ControlSubTask(CPed*)
    {"_ZN23CTaskGoToVehicleAndLean14ControlSubTaskEP4CPed", "_ZTV23CTaskGoToVehicleAndLean", 0}, // CTaskGoToVehicleAndLean::ControlSubTask(CPed*)
    {"_ZN23CTaskInteriorShopKeeper14ControlSubTaskEP4CPed", "_ZTV23CTaskInteriorShopKeeper", 0}, // CTaskInteriorShopKeeper::ControlSubTask(CPed*)
    {"_ZN21CTaskComplexArrestPed13CreateSubTaskEiP4CPed", "_ZTV21CTaskComplexArrestPed", 1}, // CTaskComplexArrestPed::CreateSubTask(int, CPed*)
    {"_ZNK20CTaskComplexCarDrive13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexCarDrive", 1}, // CTaskComplexCarDrive::CreateSubTask(int, CPed*) const
    {"_ZN31CTaskComplexCarSlowBeDraggedOut13CreateSubTaskEi", "_ZTV31CTaskComplexCarSlowBeDraggedOut", 2}, // CTaskComplexCarSlowBeDraggedOut::CreateSubTask(int)
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp13CreateSubTaskEiP4CPed", "_ZTV41CTaskComplexCarSlowBeDraggedOutAndStandUp", 1}, // CTaskComplexCarSlowBeDraggedOutAndStandUp::CreateSubTask(int, CPed*)
    {"_ZNK20CTaskComplexCopInCar13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexCopInCar", 1}, // CTaskComplexCopInCar::CreateSubTask(int, CPed*) const
    {"_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading13CreateSubTaskEiP4CPed", "_ZTV42CTaskComplexCrossRoadLookAndAchieveHeading", 1}, // CTaskComplexCrossRoadLookAndAchieveHeading::CreateSubTask(int, CPed*) const
    {"_ZN22CTaskComplexDestroyCar13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexDestroyCar", 1}, // CTaskComplexDestroyCar::CreateSubTask(int, CPed*)
    {"_ZN27CTaskComplexDestroyCarArmed13CreateSubTaskEiP4CPed", "_ZTV27CTaskComplexDestroyCarArmed", 1}, // CTaskComplexDestroyCarArmed::CreateSubTask(int, CPed*)
    {"_ZN27CTaskComplexDestroyCarMelee13CreateSubTaskEiP4CPed", "_ZTV27CTaskComplexDestroyCarMelee", 1}, // CTaskComplexDestroyCarMelee::CreateSubTask(int, CPed*)
    {"_ZNK20CTaskComplexDieInCar13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexDieInCar", 1}, // CTaskComplexDieInCar::CreateSubTask(int, CPed*) const
    {"_ZNK26CTaskComplexDriveFireTruck13CreateSubTaskEiP4CPed", "_ZTV26CTaskComplexDriveFireTruck", 1}, // CTaskComplexDriveFireTruck::CreateSubTask(int, CPed*) const
    {"_ZNK29CTaskComplexEnterBoatAsDriver13CreateSubTaskEi", "_ZTV29CTaskComplexEnterBoatAsDriver", 2}, // CTaskComplexEnterBoatAsDriver::CreateSubTask(int) const
    {"_ZN20CTaskComplexEnterCar13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexEnterCar", 1}, // CTaskComplexEnterCar::CreateSubTask(int, CPed*)
    {"_ZNK35CTaskComplexEnterCarAsPassengerWait13CreateSubTaskEiP4CPed", "_ZTV35CTaskComplexEnterCarAsPassengerWait", 1}, // CTaskComplexEnterCarAsPassengerWait::CreateSubTask(int, CPed*) const
    {"_ZNK24CTaskComplexEvasiveCower13CreateSubTaskEi", "_ZTV24CTaskComplexEvasiveCower", 2}, // CTaskComplexEvasiveCower::CreateSubTask(int) const
    {"_ZNK31CTaskComplexEvasiveDiveAndGetUp13CreateSubTaskEi", "_ZTV31CTaskComplexEvasiveDiveAndGetUp", 2}, // CTaskComplexEvasiveDiveAndGetUp::CreateSubTask(int) const
    {"_ZNK23CTaskComplexEvasiveStep13CreateSubTaskEi", "_ZTV23CTaskComplexEvasiveStep", 2}, // CTaskComplexEvasiveStep::CreateSubTask(int) const
    {"_ZN24CTaskComplexFallAndGetUp13CreateSubTaskEi", "_ZTV24CTaskComplexFallAndGetUp", 2}, // CTaskComplexFallAndGetUp::CreateSubTask(int)
    {"_ZN27CTaskComplexFallAndStayDown13CreateSubTaskEi", "_ZTV27CTaskComplexFallAndStayDown", 2}, // CTaskComplexFallAndStayDown::CreateSubTask(int)
    {"_ZNK24CTaskComplexFleeAnyMeans13CreateSubTaskEiP4CPed", "_ZTV24CTaskComplexFleeAnyMeans", 1}, // CTaskComplexFleeAnyMeans::CreateSubTask(int, CPed*) const
    {"_ZN22CTaskComplexFleeEntity13CreateSubTaskEi", "_ZTV22CTaskComplexFleeEntity", 2}, // CTaskComplexFleeEntity::CreateSubTask(int)
    {"_ZN21CTaskComplexFleePoint13CreateSubTaskEi", "_ZTV21CTaskComplexFleePoint", 2}, // CTaskComplexFleePoint::CreateSubTask(int)
    {"_ZNK32CTaskComplexFollowLeaderAnyMeans13CreateSubTaskEiPK4CPed", "_ZTV32CTaskComplexFollowLeaderAnyMeans", 1}, // CTaskComplexFollowLeaderAnyMeans::CreateSubTask(int, CPed const*) const
    {"_ZN35CTaskComplexFollowLeaderInFormation13CreateSubTaskEiPK4CPed", "_ZTV35CTaskComplexFollowLeaderInFormation", 1}, // CTaskComplexFollowLeaderInFormation::CreateSubTask(int, CPed const*)
    {"_ZNK27CTaskComplexFollowNodeRoute13CreateSubTaskEiP4CPed", "_ZTV27CTaskComplexFollowNodeRoute", 1}, // CTaskComplexFollowNodeRoute::CreateSubTask(int, CPed*) const
    {"_ZN29CTaskComplexFollowPatrolRoute13CreateSubTaskEi", "_ZTV29CTaskComplexFollowPatrolRoute", 2}, // CTaskComplexFollowPatrolRoute::CreateSubTask(int)
    {"_ZN30CTaskComplexFollowPedFootsteps13CreateSubTaskEiPK4CPed", "_ZTV30CTaskComplexFollowPedFootsteps", 1}, // CTaskComplexFollowPedFootsteps::CreateSubTask(int, CPed const*)
    {"_ZN28CTaskComplexFollowPointRoute13CreateSubTaskEiP4CPed", "_ZTV28CTaskComplexFollowPointRoute", 1}, // CTaskComplexFollowPointRoute::CreateSubTask(int, CPed*)
    {"_ZN30CTaskComplexGetUpAndStandStill13CreateSubTaskEi", "_ZTV30CTaskComplexGetUpAndStandStill", 2}, // CTaskComplexGetUpAndStandStill::CreateSubTask(int)
    {"_ZN33CTaskComplexGoToBoatSteeringWheel13CreateSubTaskEi", "_ZTV33CTaskComplexGoToBoatSteeringWheel", 2}, // CTaskComplexGoToBoatSteeringWheel::CreateSubTask(int)
    {"_ZNK36CTaskComplexGoToCarDoorAndStandStill13CreateSubTaskEiP4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", 1}, // CTaskComplexGoToCarDoorAndStandStill::CreateSubTask(int, CPed*) const
    {"_ZNK27CTaskComplexGoToPointAiming13CreateSubTaskEi", "_ZTV27CTaskComplexGoToPointAiming", 2}, // CTaskComplexGoToPointAiming::CreateSubTask(int) const
    {"_ZNK34CTaskComplexGoToPointAndStandStill13CreateSubTaskEiP4CPed", "_ZTV34CTaskComplexGoToPointAndStandStill", 1}, // CTaskComplexGoToPointAndStandStill::CreateSubTask(int, CPed*) const
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading13CreateSubTaskEi", "_ZTV51CTaskComplexGoToPointAndStandStillAndAchieveHeading", 2}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CreateSubTask(int)
    {"_ZNK29CTaskComplexGoToPointAnyMeans13CreateSubTaskEiP4CPed", "_ZTV29CTaskComplexGoToPointAnyMeans", 1}, // CTaskComplexGoToPointAnyMeans::CreateSubTask(int, CPed*) const
    {"_ZN25CTaskComplexHitPedWithCar13CreateSubTaskEi", "_ZTV25CTaskComplexHitPedWithCar", 2}, // CTaskComplexHitPedWithCar::CreateSubTask(int)
    {"_ZN30CTaskComplexInvestigateDeadPed13CreateSubTaskEiP4CPed", "_ZTV30CTaskComplexInvestigateDeadPed", 1}, // CTaskComplexInvestigateDeadPed::CreateSubTask(int, CPed*)
    {"_ZN16CTaskComplexJump13CreateSubTaskEiP4CPed", "_ZTV16CTaskComplexJump", 1}, // CTaskComplexJump::CreateSubTask(int, CPed*)
    {"_ZNK24CTaskComplexKillCriminal13CreateSubTaskEiP4CPedb", "_ZTV24CTaskComplexKillCriminal", 4}, // CTaskComplexKillCriminal::CreateSubTask(int, CPed*, bool) const
    {"_ZNK30CTaskComplexKillPedGroupOnFoot13CreateSubTaskEiP4CPed", "_ZTV30CTaskComplexKillPedGroupOnFoot", 1}, // CTaskComplexKillPedGroupOnFoot::CreateSubTask(int, CPed*) const
    {"_ZN25CTaskComplexKillPedOnFoot13CreateSubTaskEiP4CPed", "_ZTV25CTaskComplexKillPedOnFoot", 1}, // CTaskComplexKillPedOnFoot::CreateSubTask(int, CPed*)
    {"_ZN30CTaskComplexKillPedOnFootArmed13CreateSubTaskEiP4CPed", "_ZTV30CTaskComplexKillPedOnFootArmed", 1}, // CTaskComplexKillPedOnFootArmed::CreateSubTask(int, CPed*)
    {"_ZN30CTaskComplexKillPedOnFootMelee13CreateSubTaskEiP4CPed", "_ZTV30CTaskComplexKillPedOnFootMelee", 1}, // CTaskComplexKillPedOnFootMelee::CreateSubTask(int, CPed*)
    {"_ZNK21CTaskComplexLeaveBoat13CreateSubTaskEi", "_ZTV21CTaskComplexLeaveBoat", 2}, // CTaskComplexLeaveBoat::CreateSubTask(int) const
    {"_ZN20CTaskComplexLeaveCar13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexLeaveCar", 1}, // CTaskComplexLeaveCar::CreateSubTask(int, CPed*)
    {"_ZNK27CTaskComplexLeaveCarAndFlee13CreateSubTaskEi", "_ZTV27CTaskComplexLeaveCarAndFlee", 2}, // CTaskComplexLeaveCarAndFlee::CreateSubTask(int) const
    {"_ZNK29CTaskComplexLeaveCarAndWander13CreateSubTaskEi", "_ZTV29CTaskComplexLeaveCarAndWander", 2}, // CTaskComplexLeaveCarAndWander::CreateSubTask(int) const
    {"_ZNK35CTaskComplexLeaveCarAsPassengerWait13CreateSubTaskEiP4CPed", "_ZTV35CTaskComplexLeaveCarAsPassengerWait", 1}, // CTaskComplexLeaveCarAsPassengerWait::CreateSubTask(int, CPed*) const
    {"_ZN32CTaskComplexMedicTreatInjuredPed13CreateSubTaskEi", "_ZTV32CTaskComplexMedicTreatInjuredPed", 2}, // CTaskComplexMedicTreatInjuredPed::CreateSubTask(int)
    {"_ZNK27CTaskComplexMoveBackAndJump13CreateSubTaskEi", "_ZTV27CTaskComplexMoveBackAndJump", 2}, // CTaskComplexMoveBackAndJump::CreateSubTask(int) const
    {"_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading13CreateSubTaskEi", "_ZTV49CTaskComplexObserveTrafficLightsAndAchieveHeading", 2}, // CTaskComplexObserveTrafficLightsAndAchieveHeading::CreateSubTask(int) const
    {"_ZNK18CTaskComplexOnFire13CreateSubTaskEi", "_ZTV18CTaskComplexOnFire", 2}, // CTaskComplexOnFire::CreateSubTask(int) const
    {"_ZN30CTaskComplexPlayHandSignalAnim13CreateSubTaskEi", "_ZTV30CTaskComplexPlayHandSignalAnim", 2}, // CTaskComplexPlayHandSignalAnim::CreateSubTask(int)
    {"_ZNK25CTaskComplexPolicePursuit13CreateSubTaskEiP4CPed", "_ZTV25CTaskComplexPolicePursuit", 1}, // CTaskComplexPolicePursuit::CreateSubTask(int, CPed*) const
    {"_ZNK26CTaskComplexPresentIDToCop13CreateSubTaskEiPK4CPed", "_ZTV26CTaskComplexPresentIDToCop", 1}, // CTaskComplexPresentIDToCop::CreateSubTask(int, CPed const*) const
    {"_ZN29CTaskComplexProstituteSolicit13CreateSubTaskEiP4CPed", "_ZTV29CTaskComplexProstituteSolicit", 1}, // CTaskComplexProstituteSolicit::CreateSubTask(int, CPed*)
    {"_ZN25CTaskComplexReactToAttack13CreateSubTaskEi", "_ZTV25CTaskComplexReactToAttack", 2}, // CTaskComplexReactToAttack::CreateSubTask(int)
    {"_ZN29CTaskComplexReactToGunAimedAt13CreateSubTaskEiP4CPed", "_ZTV29CTaskComplexReactToGunAimedAt", 1}, // CTaskComplexReactToGunAimedAt::CreateSubTask(int, CPed*)
    {"_ZNK20CTaskComplexRoadRage13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexRoadRage", 1}, // CTaskComplexRoadRage::CreateSubTask(int, CPed*) const
    {"_ZN32CTaskComplexScreamInCarThenLeave13CreateSubTaskEiP4CPed", "_ZTV32CTaskComplexScreamInCarThenLeave", 1}, // CTaskComplexScreamInCarThenLeave::CreateSubTask(int, CPed*)
    {"_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::CreateSubTask(int, CPed*) const
    {"_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::CreateSubTask(int, CPed*) const
    {"_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::CreateSubTask(int, CPed*) const
    {"_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::CreateSubTask(int, CPed*) const
    {"_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateSubTask(int, CPed*) const
    {"_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateSubTask(int, CPed*) const
    {"_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::CreateSubTask(int, CPed*) const
    {"_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::CreateSubTask(int, CPed*) const
    {"_ZN24CTaskComplexShuffleSeats13CreateSubTaskEiP4CPed", "_ZTV24CTaskComplexShuffleSeats", 1}, // CTaskComplexShuffleSeats::CreateSubTask(int, CPed*)
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUp13CreateSubTaskEi", "_ZTV38CTaskComplexSitDownThenIdleThenStandUp", 2}, // CTaskComplexSitDownThenIdleThenStandUp::CreateSubTask(int)
    {"_ZN27CTaskComplexSmartFleeEntity13CreateSubTaskEi", "_ZTV27CTaskComplexSmartFleeEntity", 2}, // CTaskComplexSmartFleeEntity::CreateSubTask(int)
    {"_ZN26CTaskComplexSmartFleePoint13CreateSubTaskEiP4CPed", "_ZTV26CTaskComplexSmartFleePoint", 1}, // CTaskComplexSmartFleePoint::CreateSubTask(int, CPed*)
    {"_ZN20CTaskComplexStealCar13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexStealCar", 1}, // CTaskComplexStealCar::CreateSubTask(int, CPed*)
    {"_ZN22CTaskComplexStuckInAir13CreateSubTaskEiP4CPed", "_ZTV22CTaskComplexStuckInAir", 1}, // CTaskComplexStuckInAir::CreateSubTask(int, CPed*)
    {"_ZN20CTaskComplexSunbathe13CreateSubTaskEiP4CPed", "_ZTV20CTaskComplexSunbathe", 1}, // CTaskComplexSunbathe::CreateSubTask(int, CPed*)
    {"_ZN25CTaskComplexTreatAccident13CreateSubTaskEiPK4CPed", "_ZTV25CTaskComplexTreatAccident", 1}, // CTaskComplexTreatAccident::CreateSubTask(int, CPed const*)
    {"_ZN30CTaskComplexUsePairedAttractor13CreateSubTaskEiP4CPed", "_ZTV30CTaskComplexUsePairedAttractor", 1}, // CTaskComplexUsePairedAttractor::CreateSubTask(int, CPed*)
    {"_ZNK23CTaskComplexUseSwatRope13CreateSubTaskEiP4CPed", "_ZTV23CTaskComplexUseSwatRope", 1}, // CTaskComplexUseSwatRope::CreateSubTask(int, CPed*) const
    {"_ZN25CTaskComplexWaitForBackup13CreateSubTaskEiP4CPed", "_ZTV25CTaskComplexWaitForBackup", 1}, // CTaskComplexWaitForBackup::CreateSubTask(int, CPed*)
    {"_ZNK28CTaskComplexWalkAlongsidePed13CreateSubTaskEiP4CPed", "_ZTV28CTaskComplexWalkAlongsidePed", 1}, // CTaskComplexWalkAlongsidePed::CreateSubTask(int, CPed*) const
    {"_ZNK36CTaskComplexWalkRoundBuildingAttempt13CreateSubTaskEiP4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", 1}, // CTaskComplexWalkRoundBuildingAttempt::CreateSubTask(int, CPed*) const
    {"_ZNK27CTaskComplexWalkRoundObject13CreateSubTaskEiPK4CPed", "_ZTV27CTaskComplexWalkRoundObject", 1}, // CTaskComplexWalkRoundObject::CreateSubTask(int, CPed const*) const
    {"_ZN18CTaskComplexWander13CreateSubTaskEPK4CPedi", "_ZTV18CTaskComplexWander", 3}, // CTaskComplexWander::CreateSubTask(CPed const*, int)
};

} // namespace

DT_TEST(tasks_wave9, tasks_w9_first_0,
        "_ZN21CTaskComplexArrestPed18CreateFirstSubTaskEP4CPed",
        "_ZN32CTaskComplexAttractorPartnerWait18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexAvoidEntity18CreateFirstSubTaskEP4CPed",
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering18CreateFirstSubTaskEP4CPed",
        "_ZN21CTaskComplexBeInGroup18CreateFirstSubTaskEP4CPed",
        "_ZN19CTaskComplexBeStill18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed",
        "_ZN31CTaskComplexCarSlowBeDraggedOut18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 0; i < 8; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_1,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp18CreateFirstSubTaskEP4CPed",
        "_ZN16CTaskComplexChat18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexCopInCar18CreateFirstSubTaskEP4CPed",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexDestroyCar18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexDestroyCarArmed18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexDestroyCarMelee18CreateFirstSubTaskEP4CPed",
        "_ZN15CTaskComplexDie18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 8; i < 16; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_2,
        "_ZN20CTaskComplexDieInCar18CreateFirstSubTaskEP4CPed",
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexDragPedFromCar18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexDriveFireTruck18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexDrivePointRoute18CreateFirstSubTaskEP4CPed",
        "_ZN31CTaskComplexEnterAnyCarAsDriver18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexEnterBoatAsDriver18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexEnterCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 16; i < 24; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_3,
        "_ZN33CTaskComplexEnterCarAsDriverTimed18CreateFirstSubTaskEP4CPed",
        "_ZN36CTaskComplexEnterCarAsPassengerTimed18CreateFirstSubTaskEP4CPed",
        "_ZN35CTaskComplexEnterCarAsPassengerWait18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexEvasiveCower18CreateFirstSubTaskEP4CPed",
        "_ZN31CTaskComplexEvasiveDiveAndGetUp18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexEvasiveStep18CreateFirstSubTaskEP4CPed",
        "_ZN32CTaskComplexExtinguishFireOnFoot18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexExtinguishFires18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 24; i < 32; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_4,
        "_ZN18CTaskComplexFacial18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexFallAndGetUp18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexFallAndStayDown18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexFallToDeath18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexFleeAnyMeans18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexFleeEntity18CreateFirstSubTaskEP4CPed",
        "_ZN21CTaskComplexFleePoint18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexFleeShooting18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 32; i < 40; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_5,
        "_ZN32CTaskComplexFollowLeaderAnyMeans18CreateFirstSubTaskEP4CPed",
        "_ZN35CTaskComplexFollowLeaderInFormation18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexFollowNodeRoute18CreateFirstSubTaskEP4CPed",
        "_ZN35CTaskComplexFollowNodeRouteShooting18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexFollowPatrolRoute18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexFollowPedFootsteps18CreateFirstSubTaskEP4CPed",
        "_ZN28CTaskComplexFollowPointRoute18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexGangFollower18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 40; i < 48; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_6,
        "_ZN27CTaskComplexGangJoinRespond18CreateFirstSubTaskEP4CPed",
        "_ZN25CTaskComplexGetOnBoatSeat18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexGetUpAndStandStill18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexGoPickUpEntity18CreateFirstSubTaskEP4CPed",
        "_ZN25CTaskComplexGoToAttractor18CreateFirstSubTaskEP4CPed",
        "_ZN33CTaskComplexGoToBoatSteeringWheel18CreateFirstSubTaskEP4CPed",
        "_ZN36CTaskComplexGoToCarDoorAndStandStill18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexGoToPointAiming18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 48; i < 56; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_7,
        "_ZN34CTaskComplexGoToPointAndStandStill18CreateFirstSubTaskEP4CPed",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading18CreateFirstSubTaskEP4CPed",
        "_ZN39CTaskComplexGoToPointAndStandStillTimed18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexGoToPointAnyMeans18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexGotoDoorAndOpen18CreateFirstSubTaskEP4CPed",
        "_ZN28CTaskComplexHitByGunResponse18CreateFirstSubTaskEP4CPed",
        "_ZN25CTaskComplexHitPedWithCar18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexHitResponse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 56; i < 64; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_8,
        "_ZN24CTaskComplexInAirAndLand18CreateFirstSubTaskEP4CPed",
        "_ZN19CTaskComplexInWater18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexInvestigateDeadPed18CreateFirstSubTaskEP4CPed",
        "_ZN34CTaskComplexInvestigateDisturbance18CreateFirstSubTaskEP4CPed",
        "_ZN16CTaskComplexJump18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexKillAllThreats18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexKillCriminal18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexKillPedFromBoat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 64; i < 72; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_9,
        "_ZN30CTaskComplexKillPedGroupOnFoot18CreateFirstSubTaskEP4CPed",
        "_ZN25CTaskComplexKillPedOnFoot18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedOnFootArmed18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedOnFootMelee18CreateFirstSubTaskEP4CPed",
        "_ZN32CTaskComplexKillPedOnFootStealth18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexLeaveAnyCar18CreateFirstSubTaskEP4CPed",
        "_ZN21CTaskComplexLeaveBoat18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexLeaveCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 72; i < 80; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_10,
        "_ZN26CTaskComplexLeaveCarAndDie18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexLeaveCarAndFlee18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexLeaveCarAndWander18CreateFirstSubTaskEP4CPed",
        "_ZN35CTaskComplexLeaveCarAsPassengerWait18CreateFirstSubTaskEP4CPed",
        "_ZN32CTaskComplexMedicTreatInjuredPed18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexMoveBackAndJump18CreateFirstSubTaskEP4CPed",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading18CreateFirstSubTaskEP4CPed",
        "_ZN18CTaskComplexOnFire18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 80; i < 88; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_11,
        "_ZN19CTaskComplexPartner18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexPartnerDeal18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexPartnerGreet18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexPassObject18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexPlayHandSignalAnim18CreateFirstSubTaskEP4CPed",
        "_ZN25CTaskComplexPolicePursuit18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexPresentIDToCop18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexProstituteSolicit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 88; i < 96; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_12,
        "_ZN25CTaskComplexReactToAttack18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexReactToGunAimedAt18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexRoadRage18CreateFirstSubTaskEP4CPed",
        "_ZN32CTaskComplexScreamInCarThenLeave18CreateFirstSubTaskEP4CPed",
        "_ZN36CTaskComplexSeekCoverUntilTargetDead18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 96; i < 104; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_13,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed",
        "_ZN28CTaskComplexSeekEntityAiming18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexShuffleSeats18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 104; i < 112; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_14,
        "_ZN23CTaskComplexSignalAtPed18CreateFirstSubTaskEP4CPed",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexSmartFleeEntity18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexSmartFleePoint18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexStareAtPed18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexStealCar18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexStuckInAir18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexSunbathe18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 112; i < 120; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_15,
        "_ZN23CTaskComplexTrackEntity18CreateFirstSubTaskEP4CPed",
        "_ZN25CTaskComplexTreatAccident18CreateFirstSubTaskEP4CPed",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexUseAttractor18CreateFirstSubTaskEP4CPed",
        "_ZN31CTaskComplexUseAttractorPartner18CreateFirstSubTaskEP4CPed",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractor18CreateFirstSubTaskEP4CPed",
        "_ZN21CTaskComplexUseEffect18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexUseEntryExit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 120; i < 128; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_16,
        "_ZN22CTaskComplexUseGoggles18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexUseMobilePhone18CreateFirstSubTaskEP4CPed",
        "_ZN30CTaskComplexUsePairedAttractor18CreateFirstSubTaskEP4CPed",
        "_ZN32CTaskComplexUseScriptedAttractor18CreateFirstSubTaskEP4CPed",
        "_ZN28CTaskComplexUseScriptedBrain18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexUseSequence18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskComplexUseSwatRope18CreateFirstSubTaskEP4CPed",
        "_ZN26CTaskComplexUseWaterCannon18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 128; i < 136; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_17,
        "_ZN27CTaskComplexWaitAtAttractor18CreateFirstSubTaskEP4CPed",
        "_ZN25CTaskComplexWaitForBackup18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexWaitForBus18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexWaitForDryWeather18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexWaitForPed18CreateFirstSubTaskEP4CPed",
        "_ZN28CTaskComplexWalkAlongsidePed18CreateFirstSubTaskEP4CPed",
        "_ZN36CTaskComplexWalkRoundBuildingAttempt18CreateFirstSubTaskEP4CPed",
        "_ZN24CTaskComplexWalkRoundCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 136; i < 144; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_18,
        "_ZN25CTaskComplexWalkRoundFire18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexWalkRoundObject18CreateFirstSubTaskEP4CPed",
        "_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed",
        "_ZN21CTaskComplexWanderCop18CreateFirstSubTaskEP4CPed",
        "_ZN28CTaskComplexWanderProstitute18CreateFirstSubTaskEP4CPed",
        "_ZN18CTaskGangHasslePed18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskGangHassleVehicle18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskGoToVehicleAndLean18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 144; i < 152; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_19,
        "_ZN22CTaskInteriorBeInHouse18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskInteriorBeInOffice18CreateFirstSubTaskEP4CPed",
        "_ZN21CTaskInteriorGoToInfo18CreateFirstSubTaskEP4CPed",
        "_ZN23CTaskInteriorShopKeeper18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskInteriorUseInfo18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 152; i < 157; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_0,
        "_ZN21CTaskComplexArrestPed17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexAvoidEntity17CreateNextSubTaskEP4CPed",
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexBeInCouple17CreateNextSubTaskEP4CPed",
        "_ZN21CTaskComplexBeInGroup17CreateNextSubTaskEP4CPed",
        "_ZN19CTaskComplexBeStill17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed",
        "_ZN31CTaskComplexCarSlowBeDraggedOut17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 157; i < 165; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_1,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexCopInCar17CreateNextSubTaskEP4CPed",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexDestroyCar17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexDestroyCarArmed17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexDestroyCarMelee17CreateNextSubTaskEP4CPed",
        "_ZN15CTaskComplexDie17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexDieInCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 165; i < 173; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_2,
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexDriveFireTruck17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexDrivePointRoute17CreateNextSubTaskEP4CPed",
        "_ZN29CTaskComplexEnterBoatAsDriver17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexEnterCar17CreateNextSubTaskEP4CPed",
        "_ZN35CTaskComplexEnterCarAsPassengerWait17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexEvasiveCower17CreateNextSubTaskEP4CPed",
        "_ZN31CTaskComplexEvasiveDiveAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 173; i < 181; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_3,
        "_ZN23CTaskComplexEvasiveStep17CreateNextSubTaskEP4CPed",
        "_ZN32CTaskComplexExtinguishFireOnFoot17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexExtinguishFires17CreateNextSubTaskEP4CPed",
        "_ZN18CTaskComplexFacial17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexFallAndGetUp17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexFallToDeath17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexFleeAnyMeans17CreateNextSubTaskEP4CPed",
        "_ZN21CTaskComplexFleePoint17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 181; i < 189; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_4,
        "_ZN24CTaskComplexFleeShooting17CreateNextSubTaskEP4CPed",
        "_ZN32CTaskComplexFollowLeaderAnyMeans17CreateNextSubTaskEP4CPed",
        "_ZN35CTaskComplexFollowLeaderInFormation17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexFollowNodeRoute17CreateNextSubTaskEP4CPed",
        "_ZN35CTaskComplexFollowNodeRouteShooting17CreateNextSubTaskEP4CPed",
        "_ZN29CTaskComplexFollowPatrolRoute17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexFollowPedFootsteps17CreateNextSubTaskEP4CPed",
        "_ZN28CTaskComplexFollowPointRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 189; i < 197; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_5,
        "_ZN24CTaskComplexGangFollower17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexGangJoinRespond17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexGangLeader17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexGetUpAndStandStill17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexGoPickUpEntity17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexGoToAttractor17CreateNextSubTaskEP4CPed",
        "_ZN36CTaskComplexGoToCarDoorAndStandStill17CreateNextSubTaskEP4CPed",
        "_ZN34CTaskComplexGoToPointAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 197; i < 205; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_6,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading17CreateNextSubTaskEP4CPed",
        "_ZN29CTaskComplexGoToPointAnyMeans17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexGotoDoorAndOpen17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexHitPedWithCar17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexInAirAndLand17CreateNextSubTaskEP4CPed",
        "_ZN19CTaskComplexInWater17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexInvestigateDeadPed17CreateNextSubTaskEP4CPed",
        "_ZN34CTaskComplexInvestigateDisturbance17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 205; i < 213; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_7,
        "_ZN16CTaskComplexJump17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexKillAllThreats17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexKillCriminal17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexKillPedFromBoat17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedGroupOnFoot17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexKillPedOnFoot17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedOnFootArmed17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedOnFootMelee17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 213; i < 221; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_8,
        "_ZN32CTaskComplexKillPedOnFootStealth17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexLeaveCar17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexLeaveCarAndFlee17CreateNextSubTaskEP4CPed",
        "_ZN29CTaskComplexLeaveCarAndWander17CreateNextSubTaskEP4CPed",
        "_ZN35CTaskComplexLeaveCarAsPassengerWait17CreateNextSubTaskEP4CPed",
        "_ZN32CTaskComplexMedicTreatInjuredPed17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexMoveBackAndJump17CreateNextSubTaskEP4CPed",
        "_ZN32CTaskComplexObserveTrafficLights17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 221; i < 229; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_9,
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading17CreateNextSubTaskEP4CPed",
        "_ZN19CTaskComplexPartner17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexPassObject17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexPresentIDToCop17CreateNextSubTaskEP4CPed",
        "_ZN29CTaskComplexProstituteSolicit17CreateNextSubTaskEP4CPed",
        "_ZN29CTaskComplexReactToGunAimedAt17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexRoadRage17CreateNextSubTaskEP4CPed",
        "_ZN32CTaskComplexScreamInCarThenLeave17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 229; i < 237; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_10,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 237; i < 245; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_11,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE17CreateNextSubTaskEP4CPed",
        "_ZN28CTaskComplexSeekEntityAiming17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexShuffleSeats17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexSignalAtPed17CreateNextSubTaskEP4CPed",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexSmartFleeEntity17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexSmartFleePoint17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexStareAtPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 245; i < 253; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_12,
        "_ZN20CTaskComplexStealCar17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexStuckInAir17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexSunbathe17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexTrackEntity17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexTreatAccident17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexUseAttractor17CreateNextSubTaskEP4CPed",
        "_ZN21CTaskComplexUseEffect17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexUseEntryExit17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 253; i < 261; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_13,
        "_ZN22CTaskComplexUseGoggles17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexUseMobilePhone17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexUsePairedAttractor17CreateNextSubTaskEP4CPed",
        "_ZN28CTaskComplexUseScriptedBrain17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexUseSequence17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexUseSwatRope17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexWaitForBackup17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexWaitForBus17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 261; i < 269; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_14,
        "_ZN29CTaskComplexWaitForDryWeather17CreateNextSubTaskEP4CPed",
        "_ZN28CTaskComplexWalkAlongsidePed17CreateNextSubTaskEP4CPed",
        "_ZN36CTaskComplexWalkRoundBuildingAttempt17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexWalkRoundCar17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexWalkRoundObject17CreateNextSubTaskEP4CPed",
        "_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed",
        "_ZN21CTaskComplexWanderCop17CreateNextSubTaskEP4CPed",
        "_ZN18CTaskGangHasslePed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 269; i < 277; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_15,
        "_ZN22CTaskGangHassleVehicle17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskGoToVehicleAndLean17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskInteriorBeInHouse17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskInteriorBeInOffice17CreateNextSubTaskEP4CPed",
        "_ZN21CTaskInteriorGoToInfo17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskInteriorShopKeeper17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskInteriorUseInfo17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 277; i < 284; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0,
        "_ZN21CTaskComplexArrestPed14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexAvoidEntity14ControlSubTaskEP4CPed",
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexBeInCouple14ControlSubTaskEP4CPed",
        "_ZN21CTaskComplexBeInGroup14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed",
        "_ZN16CTaskComplexChat14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexCopInCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 284; i < 292; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1,
        "_ZN22CTaskComplexDestroyCar14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexDestroyCarArmed14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexDestroyCarMelee14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexDieInCar14ControlSubTaskEP4CPed",
        "_ZN26CTaskComplexDragPedFromCar14ControlSubTaskEP4CPed",
        "_ZN26CTaskComplexDriveFireTruck14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexEnterCar14ControlSubTaskEP4CPed",
        "_ZN33CTaskComplexEnterCarAsDriverTimed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 292; i < 300; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2,
        "_ZN36CTaskComplexEnterCarAsPassengerTimed14ControlSubTaskEP4CPed",
        "_ZN35CTaskComplexEnterCarAsPassengerWait14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexExtinguishFires14ControlSubTaskEP4CPed",
        "_ZN18CTaskComplexFacial14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexFallToDeath14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexFleeAnyMeans14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexFleeEntity14ControlSubTaskEP4CPed",
        "_ZN21CTaskComplexFleePoint14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 300; i < 308; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3,
        "_ZN24CTaskComplexFleeShooting14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexFollowLeaderAnyMeans14ControlSubTaskEP4CPed",
        "_ZN35CTaskComplexFollowLeaderInFormation14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexFollowNodeRoute14ControlSubTaskEP4CPed",
        "_ZN35CTaskComplexFollowNodeRouteShooting14ControlSubTaskEP4CPed",
        "_ZN29CTaskComplexFollowPatrolRoute14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexFollowPedFootsteps14ControlSubTaskEP4CPed",
        "_ZN28CTaskComplexFollowPointRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 308; i < 316; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4,
        "_ZN24CTaskComplexGangFollower14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexGangJoinRespond14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexGangLeader14ControlSubTaskEP4CPed",
        "_ZN26CTaskComplexGoPickUpEntity14ControlSubTaskEP4CPed",
        "_ZN33CTaskComplexGoToBoatSteeringWheel14ControlSubTaskEP4CPed",
        "_ZN36CTaskComplexGoToCarDoorAndStandStill14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexGoToPointAiming14ControlSubTaskEP4CPed",
        "_ZN34CTaskComplexGoToPointAndStandStill14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 316; i < 324; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_5,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading14ControlSubTaskEP4CPed",
        "_ZN39CTaskComplexGoToPointAndStandStillTimed14ControlSubTaskEP4CPed",
        "_ZN29CTaskComplexGoToPointAnyMeans14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexGotoDoorAndOpen14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexInAirAndLand14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexInvestigateDeadPed14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexKillCriminal14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexKillPedFromBoat14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 324; i < 332; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6,
        "_ZN25CTaskComplexKillPedOnFoot14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedOnFootArmed14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedOnFootMelee14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexKillPedOnFootStealth14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexLeaveCar14ControlSubTaskEP4CPed",
        "_ZN35CTaskComplexLeaveCarAsPassengerWait14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexMedicTreatInjuredPed14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexObserveTrafficLights14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 332; i < 340; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7,
        "_ZN18CTaskComplexOnFire14ControlSubTaskEP4CPed",
        "_ZN19CTaskComplexPartner14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexPassObject14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexPlayHandSignalAnim14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexPolicePursuit14ControlSubTaskEP4CPed",
        "_ZN29CTaskComplexProstituteSolicit14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexReactToAttack14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexRoadRage14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 340; i < 348; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8,
        "_ZN32CTaskComplexScreamInCarThenLeave14ControlSubTaskEP4CPed",
        "_ZN36CTaskComplexSeekCoverUntilTargetDead14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 348; i < 356; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed",
        "_ZN28CTaskComplexSeekEntityAiming14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexShuffleSeats14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexSignalAtPed14ControlSubTaskEP4CPed",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexSmartFleeEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 356; i < 364; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10,
        "_ZN26CTaskComplexSmartFleePoint14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexStareAtPed14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexStealCar14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexStuckInAir14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexSunbathe14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexTrackEntity14ControlSubTaskEP4CPed",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord14ControlSubTaskEP4CPed",
        "_ZN21CTaskComplexUseEffect14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 364; i < 372; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11,
        "_ZN22CTaskComplexUseGoggles14ControlSubTaskEP4CPed",
        "_ZN26CTaskComplexUseMobilePhone14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexUsePairedAttractor14ControlSubTaskEP4CPed",
        "_ZN28CTaskComplexUseScriptedBrain14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexUseSwatRope14ControlSubTaskEP4CPed",
        "_ZN26CTaskComplexUseWaterCannon14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexWaitForPed14ControlSubTaskEP4CPed",
        "_ZN28CTaskComplexWalkAlongsidePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 372; i < 380; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexWalkRoundCar14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexWalkRoundFire14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexWalkRoundObject14ControlSubTaskEP4CPed",
        "_ZN18CTaskComplexWander14ControlSubTaskEP4CPed",
        "_ZN21CTaskComplexWanderCop14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexWanderFlee14ControlSubTaskEP4CPed",
        "_ZN18CTaskGangHasslePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 380; i < 388; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13,
        "_ZN22CTaskGangHassleVehicle14ControlSubTaskEP4CPed",
        "_ZN23CTaskGoToVehicleAndLean14ControlSubTaskEP4CPed",
        "_ZN23CTaskInteriorShopKeeper14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 388; i < 391; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_0,
        "_ZN21CTaskComplexArrestPed13CreateSubTaskEiP4CPed",
        "_ZNK20CTaskComplexCarDrive13CreateSubTaskEiP4CPed",
        "_ZN31CTaskComplexCarSlowBeDraggedOut13CreateSubTaskEi",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp13CreateSubTaskEiP4CPed",
        "_ZNK20CTaskComplexCopInCar13CreateSubTaskEiP4CPed",
        "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading13CreateSubTaskEiP4CPed",
        "_ZN22CTaskComplexDestroyCar13CreateSubTaskEiP4CPed",
        "_ZN27CTaskComplexDestroyCarArmed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 391; i < 399; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_1,
        "_ZN27CTaskComplexDestroyCarMelee13CreateSubTaskEiP4CPed",
        "_ZNK20CTaskComplexDieInCar13CreateSubTaskEiP4CPed",
        "_ZNK26CTaskComplexDriveFireTruck13CreateSubTaskEiP4CPed",
        "_ZNK29CTaskComplexEnterBoatAsDriver13CreateSubTaskEi",
        "_ZN20CTaskComplexEnterCar13CreateSubTaskEiP4CPed",
        "_ZNK35CTaskComplexEnterCarAsPassengerWait13CreateSubTaskEiP4CPed",
        "_ZNK24CTaskComplexEvasiveCower13CreateSubTaskEi",
        "_ZNK31CTaskComplexEvasiveDiveAndGetUp13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 399; i < 407; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_2,
        "_ZNK23CTaskComplexEvasiveStep13CreateSubTaskEi",
        "_ZN24CTaskComplexFallAndGetUp13CreateSubTaskEi",
        "_ZN27CTaskComplexFallAndStayDown13CreateSubTaskEi",
        "_ZNK24CTaskComplexFleeAnyMeans13CreateSubTaskEiP4CPed",
        "_ZN22CTaskComplexFleeEntity13CreateSubTaskEi",
        "_ZN21CTaskComplexFleePoint13CreateSubTaskEi",
        "_ZNK32CTaskComplexFollowLeaderAnyMeans13CreateSubTaskEiPK4CPed",
        "_ZN35CTaskComplexFollowLeaderInFormation13CreateSubTaskEiPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 407; i < 415; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_3,
        "_ZNK27CTaskComplexFollowNodeRoute13CreateSubTaskEiP4CPed",
        "_ZN29CTaskComplexFollowPatrolRoute13CreateSubTaskEi",
        "_ZN30CTaskComplexFollowPedFootsteps13CreateSubTaskEiPK4CPed",
        "_ZN28CTaskComplexFollowPointRoute13CreateSubTaskEiP4CPed",
        "_ZN30CTaskComplexGetUpAndStandStill13CreateSubTaskEi",
        "_ZN33CTaskComplexGoToBoatSteeringWheel13CreateSubTaskEi",
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill13CreateSubTaskEiP4CPed",
        "_ZNK27CTaskComplexGoToPointAiming13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 415; i < 423; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_4,
        "_ZNK34CTaskComplexGoToPointAndStandStill13CreateSubTaskEiP4CPed",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading13CreateSubTaskEi",
        "_ZNK29CTaskComplexGoToPointAnyMeans13CreateSubTaskEiP4CPed",
        "_ZN25CTaskComplexHitPedWithCar13CreateSubTaskEi",
        "_ZN30CTaskComplexInvestigateDeadPed13CreateSubTaskEiP4CPed",
        "_ZN16CTaskComplexJump13CreateSubTaskEiP4CPed",
        "_ZNK24CTaskComplexKillCriminal13CreateSubTaskEiP4CPedb",
        "_ZNK30CTaskComplexKillPedGroupOnFoot13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 423; i < 431; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_5,
        "_ZN25CTaskComplexKillPedOnFoot13CreateSubTaskEiP4CPed",
        "_ZN30CTaskComplexKillPedOnFootArmed13CreateSubTaskEiP4CPed",
        "_ZN30CTaskComplexKillPedOnFootMelee13CreateSubTaskEiP4CPed",
        "_ZNK21CTaskComplexLeaveBoat13CreateSubTaskEi",
        "_ZN20CTaskComplexLeaveCar13CreateSubTaskEiP4CPed",
        "_ZNK27CTaskComplexLeaveCarAndFlee13CreateSubTaskEi",
        "_ZNK29CTaskComplexLeaveCarAndWander13CreateSubTaskEi",
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 431; i < 439; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_6,
        "_ZN32CTaskComplexMedicTreatInjuredPed13CreateSubTaskEi",
        "_ZNK27CTaskComplexMoveBackAndJump13CreateSubTaskEi",
        "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading13CreateSubTaskEi",
        "_ZNK18CTaskComplexOnFire13CreateSubTaskEi",
        "_ZN30CTaskComplexPlayHandSignalAnim13CreateSubTaskEi",
        "_ZNK25CTaskComplexPolicePursuit13CreateSubTaskEiP4CPed",
        "_ZNK26CTaskComplexPresentIDToCop13CreateSubTaskEiPK4CPed",
        "_ZN29CTaskComplexProstituteSolicit13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 439; i < 447; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_7,
        "_ZN25CTaskComplexReactToAttack13CreateSubTaskEi",
        "_ZN29CTaskComplexReactToGunAimedAt13CreateSubTaskEiP4CPed",
        "_ZNK20CTaskComplexRoadRage13CreateSubTaskEiP4CPed",
        "_ZN32CTaskComplexScreamInCarThenLeave13CreateSubTaskEiP4CPed",
        "_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13CreateSubTaskEiP4CPed",
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13CreateSubTaskEiP4CPed",
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13CreateSubTaskEiP4CPed",
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 447; i < 455; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_8,
        "_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13CreateSubTaskEiP4CPed",
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13CreateSubTaskEiP4CPed",
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13CreateSubTaskEiP4CPed",
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13CreateSubTaskEiP4CPed",
        "_ZN24CTaskComplexShuffleSeats13CreateSubTaskEiP4CPed",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp13CreateSubTaskEi",
        "_ZN27CTaskComplexSmartFleeEntity13CreateSubTaskEi",
        "_ZN26CTaskComplexSmartFleePoint13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 455; i < 463; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_9,
        "_ZN20CTaskComplexStealCar13CreateSubTaskEiP4CPed",
        "_ZN22CTaskComplexStuckInAir13CreateSubTaskEiP4CPed",
        "_ZN20CTaskComplexSunbathe13CreateSubTaskEiP4CPed",
        "_ZN25CTaskComplexTreatAccident13CreateSubTaskEiPK4CPed",
        "_ZN30CTaskComplexUsePairedAttractor13CreateSubTaskEiP4CPed",
        "_ZNK23CTaskComplexUseSwatRope13CreateSubTaskEiP4CPed",
        "_ZN25CTaskComplexWaitForBackup13CreateSubTaskEiP4CPed",
        "_ZNK28CTaskComplexWalkAlongsidePed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 463; i < 471; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_10,
        "_ZNK36CTaskComplexWalkRoundBuildingAttempt13CreateSubTaskEiP4CPed",
        "_ZNK27CTaskComplexWalkRoundObject13CreateSubTaskEiPK4CPed",
        "_ZN18CTaskComplexWander13CreateSubTaskEPK4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 471; i < 474; ++i) runEntry(c, kEntries[i], g);
}
