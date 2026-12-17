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
//
// Triage round (r9: 53/61 cases bad, 51 crash + 2 fail):
//  - ROOT CAUSE (adapter): this file used per-side fixture
//    buffers, regressing the wave-8 shared-buffer fix. Scalar
//    fields sharing an 8-byte lane with a pointer field picked
//    up different low-32 address bits per side (the ctrl_8 /
//    ctrl_10 fails), and the heap-lane compare memcpy'd wild
//    scalar-pair addresses with no mapped() guard (adapter-
//    side crashes). Now one shared Side, reset -> original ->
//    snapshot -> reset -> reversed, exactly like wave 8, and
//    the heap compare is mincore-guarded.
//  - Bad cases split per entry x 3 lane variants (e: lanes =
//    fake entity, p: lanes = fake ped -- target-ped bodies
//    dereference ped intelligence at +0x538, which the entity
//    buffer leaves null; s: scalar lanes only, no pointer
//    lanes -- bodies that index tables by an aligned scalar
//    field no longer see a huge pointer-low-dword index).
//    Passing any variant verifies the symbol; the 8 passing
//    grouped cases are unchanged in shape.
//  - Fixture hardening: CAnimManager anim blocks + assoc
//    groups and CModelInfo::ms_modelInfoPtrs[0..4096) seeded
//    (subtask ctors look these up unchecked; all were null /
//    empty in the unbooted libraries), RwObject/weapon-clump
//    lanes planted on ped/entity, generic fake vtable now
//    also zeroes x1/v0 so float/vector-returning virtuals
//    return 0 instead of register garbage.
#include "../framework.h"

#include <cstdlib>
#include <initializer_list>
#include <sys/mman.h>
#include <unistd.h>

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
long fakeGeneric(void*) {
#if defined(__aarch64__)
    // Also zero x1/v0: float/double/vector-returning virtuals
    // read s0/d0/v0, which a plain `return 0` leaves as garbage.
    __asm__ volatile("mov x0, #0\n mov x1, #0\n movi v0.16b, #0\n"
                     ::
                         : "x0", "x1", "v0");
#endif
    return 0;
}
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
    alignas(16) unsigned char assocGroups[256 * 0x20];
    Pool shared[12]{};
    unsigned char sharedFlags[12][64];
    struct RefNode { void* next; void* ref; };
    RefNode nodes[64];
    unsigned char workBuf[0x1000];
};

// Snapshot of the shared state after the original call (wave 8
// shared-buffer pattern; see triage note in the header).
struct Snap {
    unsigned char task[16 * 0xA8], alloc[16 * 0x30];
    unsigned char point[16 * 0x64], node[16 * 0x24];
    unsigned char patrol[16 * 0x1A4];
    unsigned char taskFlags[64], allocFlags[64], pointFlags[64];
    unsigned char nodeFlags[64], patrolFlags[64];
    int taskFree = 0, allocFree = 0, pointFree = 0, nodeFree = 0;
    int patrolFree = 0;
    unsigned char entBuf[0x1000], pedBuf[0x1000];
    unsigned char objBuf[0xA8], subBuf[0xA8];
    unsigned char intelBuf[0x400], auxBuf[0x1000], matBuf[0x80];
    unsigned char sharedFlags[12][64];
    int sharedFree[12];
    Side::RefNode nodes[64];
};

struct Guards {
    Side s;
    Snap snap;
    struct Slot { void** slot = nullptr; void* saved = nullptr; };
    Slot slots[48];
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
    // Seeded CAnimBlock table + assoc groups + model infos
    // (subtask ctors look these up unchecked; see header).
    static constexpr int kAnimBlocks = 10;
    unsigned char* animO = nullptr; unsigned char* animR = nullptr;
    int32_t* numAnimO = nullptr; int32_t* numAnimR = nullptr;
    unsigned char animSavedO[kAnimBlocks * 0x20];
    unsigned char animSavedR[kAnimBlocks * 0x20];
    int32_t numAnimSavedO = 0, numAnimSavedR = 0;
    void** assocO = nullptr; void** assocR = nullptr;
    void* assocSavedO = nullptr; void* assocSavedR = nullptr;
    static constexpr int kModelInfos = 4096;
    void** modelO = nullptr; void** modelR = nullptr;
    void* modelSavedO[kModelInfos];
    void* modelSavedR[kModelInfos];

    bool installPool(dt::Ctx& c, const char* sym, Pool* pool) {
        void** so = c.orig<void**>(sym);
        void** sr = c.rev<void**>(sym);
        if (!so || !sr) { c.check(false, sym); return false; }
        slots[nslots++] = {so, *so}; *so = pool;
        slots[nslots++] = {sr, *sr}; *sr = pool;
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
        ok = installPool(c, "_ZN6CPools12ms_pTaskPoolE", &s.task.pool) && ok;
        ok = installPool(c, "_ZN6CPools21ms_pTaskAllocatorPoolE", &s.alloc.pool) && ok;
        ok = installPool(c, "_ZN6CPools18ms_pPointRoutePoolE", &s.point.pool) && ok;
        ok = installPool(c, "_ZN6CPools17ms_pNodeRoutePoolE", &s.node.pool) && ok;
        ok = installPool(c, "_ZN6CPools19ms_pPatrolRoutePoolE", &s.patrol.pool) && ok;
        for (int i = 0; i < 12; ++i)
            ok = installPool(c, kSharedPools[i], &s.shared[i]) && ok;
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
        ok = resolve(c, "_ZN12CAnimManager14ms_aAnimBlocksE", animO, animR, false) && ok;
        ok = resolve(c, "_ZN12CAnimManager16ms_numAnimBlocksE", numAnimO, numAnimR, false) && ok;
        ok = resolve(c, "_ZN12CAnimManager19ms_aAnimAssocGroupsE", assocO, assocR, false) && ok;
        ok = resolve(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", modelO, modelR, false) && ok;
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
        if (animO) std::memcpy(animSavedO, animO, sizeof animSavedO);
        if (animR) std::memcpy(animSavedR, animR, sizeof animSavedR);
        if (numAnimO) numAnimSavedO = *numAnimO;
        if (numAnimR) numAnimSavedR = *numAnimR;
        if (assocO) assocSavedO = *assocO;
        if (assocR) assocSavedR = *assocR;
        if (modelO) std::memcpy(modelSavedO, modelO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelSavedR, modelR, sizeof modelSavedR);
        return ok;
    }

    static void seedAnim(unsigned char* blocks, int32_t* num) {
        static const char* const kNames[kAnimBlocks] = {
            "w9grp0", "w9grp1", "w9grp2", "w9grp3", "beach",
            "sunbathe", "playidles", "gangs", "attractors", "ghands"};
        std::memset(blocks, 0, kAnimBlocks * 0x20);
        for (int i = 0; i < kAnimBlocks; ++i) {
            std::snprintf(reinterpret_cast<char*>(blocks + i * 0x20), 16,
                          "%s", kNames[i]);
            put<int16_t>(blocks + i * 0x20, 0x12, 3); // numRefs
            put<int32_t>(blocks + i * 0x20, 0x14, i * 4); // animIndex
            // numAnims stays 0: GetAnimation returns null.
        }
        *num = kAnimBlocks;
    }

    // laneMode: 0 lanes = entity, 1 lanes = ped, 2 scalar only.
    void seed(int iter, int laneMode) {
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
        put<void*>(s.entBuf, 0x20, s.auxBuf + 0x800); // m_pRwObject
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
        // Aux (player data / ped stats / RwObject stand-in).
        std::memset(s.auxBuf, 0, sizeof s.auxBuf);
        put<void*>(s.auxBuf, 0, g_genericVtable);
        put<void*>(s.auxBuf, 0x400, g_genericVtable);
        put<void*>(s.auxBuf, 0x800, g_genericVtable);
        // Ped: curated zeroed state (see header).
        std::memset(s.pedBuf, 0, sizeof s.pedBuf);
        put<void*>(s.pedBuf, 0, g_genericVtable);
        put<float>(s.pedBuf, 0x08, p + 1.0f);
        put<float>(s.pedBuf, 0x0C, p + 11.0f);
        put<float>(s.pedBuf, 0x10, 3.0f);
        put<float>(s.pedBuf, 0x14, 0.5f);
        put<void*>(s.pedBuf, 0x18, s.matBuf);
        put<void*>(s.pedBuf, 0x20, s.auxBuf + 0x800); // m_pRwObject
        put<int16_t>(s.pedBuf, 0x32, 1);
        s.pedBuf[0x5A] = 3; // entity type: ped
        put<float>(s.pedBuf, 0xB0, 70.0f);
        put<void*>(s.pedBuf, 0x538, s.intelBuf); // m_pPedIntelligence
        put<void*>(s.pedBuf, 0x540, s.auxBuf);   // m_pPlayerData
        if (iter == 1 || iter == 3)
            s.pedBuf[0x585] = 1; // in-vehicle flag byte
        put<void*>(s.pedBuf, 0x650, s.auxBuf + 0x800); // m_pWeaponClump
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
        // pointer lanes per laneMode (vtable/parent/subtask
        // planted by caller).
        void* lane = laneMode == 0 ? static_cast<void*>(s.entBuf)
                     : laneMode == 1 ? static_cast<void*>(s.pedBuf)
                                     : nullptr;
        for (unsigned char* buf : {s.objBuf, s.subBuf}) {
            if (iter == 0 || iter == 3) {
                std::memset(buf, 0, 0xA8);
            } else {
                const unsigned char v = iter == 1 ? 1 : 2;
                for (int i = 0; i < 0xA8; ++i)
                    buf[i] = (i % 4 == 0) ? v : 0;
            }
            if (lane)
                for (int off = 0; off < 0xA8; off += 8)
                    put<void*>(buf, off, lane);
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
        std::memset(s.assocGroups, 0, sizeof s.assocGroups);
    }
    // Identical starting state for one call, either side.
    void reset(int iter, int laneMode) {
        seed(iter, laneMode);
        if (refSlotO) *refSlotO = &s.nodes[0];
        if (refSlotR) *refSlotR = &s.nodes[0];
        for (unsigned char* pl : {playersO, playersR}) {
            if (!pl) continue;
            std::memset(pl, 0, 0x400);
            put<void*>(pl, 0, s.pedBuf);
        }
        if (focusO) *focusO = 0;
        if (focusR) *focusR = 0;
        if (timeO) *timeO = 100000u + iter * 1111u;
        if (timeR) *timeR = 100000u + iter * 1111u;
        if (frameO) *frameO = 777u + iter;
        if (frameR) *frameR = 777u + iter;
        if (stepO) *stepO = 0.5f;
        if (stepR) *stepR = 0.5f;
        if (workPtrO) *workPtrO = s.workBuf;
        if (workPtrR) *workPtrR = s.workBuf;
        if (workPosO) *workPosO = 0;
        if (workPosR) *workPosR = 0;
        if (workSizeO) *workSizeO = 0x800;
        if (workSizeR) *workSizeR = 0x800;
        if (fenceO) *fenceO = 0;
        if (fenceR) *fenceR = 0;
        if (animO && numAnimO) seedAnim(animO, numAnimO);
        if (animR && numAnimR) seedAnim(animR, numAnimR);
        if (assocO) *assocO = s.assocGroups;
        if (assocR) *assocR = s.assocGroups;
        // Model-info stand-in: entity buffer (generic vtable,
        // zeroed fields) for every seeded index.
        if (modelO)
            for (int i = 0; i < kModelInfos; ++i) modelO[i] = s.entBuf;
        if (modelR)
            for (int i = 0; i < kModelInfos; ++i) modelR[i] = s.entBuf;
        std::srand(4242 + iter);
    }
    void snapshot() {
        std::memcpy(snap.task, s.task.storage, sizeof snap.task);
        std::memcpy(snap.alloc, s.alloc.storage, sizeof snap.alloc);
        std::memcpy(snap.point, s.point.storage, sizeof snap.point);
        std::memcpy(snap.node, s.node.storage, sizeof snap.node);
        std::memcpy(snap.patrol, s.patrol.storage, sizeof snap.patrol);
        std::memcpy(snap.taskFlags, s.task.flags, sizeof snap.taskFlags);
        std::memcpy(snap.allocFlags, s.alloc.flags, sizeof snap.allocFlags);
        std::memcpy(snap.pointFlags, s.point.flags, sizeof snap.pointFlags);
        std::memcpy(snap.nodeFlags, s.node.flags, sizeof snap.nodeFlags);
        std::memcpy(snap.patrolFlags, s.patrol.flags, sizeof snap.patrolFlags);
        snap.taskFree = s.task.pool.freeIndex;
        snap.allocFree = s.alloc.pool.freeIndex;
        snap.pointFree = s.point.pool.freeIndex;
        snap.nodeFree = s.node.pool.freeIndex;
        snap.patrolFree = s.patrol.pool.freeIndex;
        std::memcpy(snap.entBuf, s.entBuf, sizeof snap.entBuf);
        std::memcpy(snap.pedBuf, s.pedBuf, sizeof snap.pedBuf);
        std::memcpy(snap.objBuf, s.objBuf, sizeof snap.objBuf);
        std::memcpy(snap.subBuf, s.subBuf, sizeof snap.subBuf);
        std::memcpy(snap.intelBuf, s.intelBuf, sizeof snap.intelBuf);
        std::memcpy(snap.auxBuf, s.auxBuf, sizeof snap.auxBuf);
        std::memcpy(snap.matBuf, s.matBuf, sizeof snap.matBuf);
        std::memcpy(snap.sharedFlags, s.sharedFlags, sizeof snap.sharedFlags);
        for (int i = 0; i < 12; ++i) snap.sharedFree[i] = s.shared[i].freeIndex;
        std::memcpy(snap.nodes, s.nodes, sizeof snap.nodes);
    }
    ~Guards() {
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
        if (animO) std::memcpy(animO, animSavedO, sizeof animSavedO);
        if (animR) std::memcpy(animR, animSavedR, sizeof animSavedR);
        if (numAnimO) *numAnimO = numAnimSavedO;
        if (numAnimR) *numAnimR = numAnimSavedR;
        if (assocO) *assocO = assocSavedO;
        if (assocR) *assocR = assocSavedR;
        if (modelO) std::memcpy(modelO, modelSavedO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelR, modelSavedR, sizeof modelSavedR);
    }
};

// Classify a pointer against the shared fixtures.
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

// True when [p, p+n) is mapped; guards the heap-lane compare
// against wild addresses formed by scalar field pairs (wave 8).
bool mapped(const void* p, size_t n) {
    static const long page = sysconf(_SC_PAGESIZE);
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    const uintptr_t start = a & ~static_cast<uintptr_t>(page - 1);
    const uintptr_t end = (a + n + page - 1) &
                          ~static_cast<uintptr_t>(page - 1);
    unsigned char vec[8] = {};
    if ((end - start) / page > sizeof vec) return false;
    return mincore(reinterpret_cast<void*>(start),
                   end - start, vec) == 0;
}

// Compare snapshot vs current shared buffers. Shared addresses
// mean fixture lanes must match exactly; only vtable/function
// lanes and heap pointees (head compared, mincore-guarded)
// are normalised. patSeed >= 0 masks unwritten fill pattern.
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
    auto inShared = [&](uint64_t p) {
        return g.s.task.offsetOf(p) >= 0 || g.s.alloc.offsetOf(p) >= 0 ||
               g.s.point.offsetOf(p) >= 0 || g.s.node.offsetOf(p) >= 0 ||
               g.s.patrol.offsetOf(p) >= 0 ||
               relOff(p, g.s.entBuf, sizeof g.s.entBuf) >= 0 ||
               relOff(p, g.s.pedBuf, sizeof g.s.pedBuf) >= 0 ||
               relOff(p, g.s.objBuf, sizeof g.s.objBuf) >= 0 ||
               relOff(p, g.s.subBuf, sizeof g.s.subBuf) >= 0 ||
               relOff(p, g.s.intelBuf, sizeof g.s.intelBuf) >= 0 ||
               relOff(p, g.s.auxBuf, sizeof g.s.auxBuf) >= 0 ||
               relOff(p, g.s.matBuf, sizeof g.s.matBuf) >= 0 ||
               relOff(p, g.s.nodes, sizeof g.s.nodes) >= 0;
    };
    for (size_t off = 0; off + 8 <= n; off += 8) {
        const uint64_t a = get<uint64_t>(ob, off);
        const uint64_t b = get<uint64_t>(rb, off);
        if (a == b) continue;
        if (off == 0) { // vtable lane of an object/slot buffer
            put<uint64_t>(ob, off, 0xB000);
            put<uint64_t>(rb, off, 0xB000);
            continue;
        }
        if (!ptrLike(a) || !ptrLike(b)) continue;
        if (inShared(a) || inShared(b)) continue; // raw diff fails
        const bool nearO = a > fo - 0x8000000 && a < fo + 0x8000000;
        const bool nearR = b > fr - 0x8000000 && b < fr + 0x8000000;
        if (nearO && nearR) { // vtable / function lane
            put<uint64_t>(ob, off, 0xB002);
            put<uint64_t>(rb, off, 0xB002);
        } else if (!nearO && !nearR &&
                   mapped(reinterpret_cast<const void*>(a), 0x1C) &&
                   mapped(reinterpret_cast<const void*>(b), 0x1C)) {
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
    char tag[560];
    auto tagged = [&](const char* buf) {
        std::snprintf(tag, sizeof tag, "%s [%s]", what, buf);
        return tag;
    };
    expectNorm(c, g.snap.objBuf, g.s.objBuf, 0xA8, g, fnO, fnR, -1, tagged("obj"));
    expectNorm(c, g.snap.subBuf, g.s.subBuf, 0xA8, g, fnO, fnR, -1, tagged("sub"));
    expectNorm(c, g.snap.pedBuf, g.s.pedBuf, sizeof g.snap.pedBuf, g, fnO, fnR, -1, tagged("ped"));
    expectNorm(c, g.snap.entBuf, g.s.entBuf, sizeof g.snap.entBuf, g, fnO, fnR, -1, tagged("ent"));
    expectNorm(c, g.snap.intelBuf, g.s.intelBuf, sizeof g.snap.intelBuf, g, fnO, fnR, -1, tagged("intel"));
    expectNorm(c, g.snap.auxBuf, g.s.auxBuf, sizeof g.snap.auxBuf, g, fnO, fnR, -1, tagged("aux"));
    expectNorm(c, g.snap.matBuf, g.s.matBuf, sizeof g.snap.matBuf, g, fnO, fnR, -1, tagged("mat"));
    expectNorm(c, g.snap.task, g.s.task.storage, sizeof g.snap.task, g, fnO, fnR, 0x33 + iter, tagged("taskpool"));
    expectNorm(c, g.snap.alloc, g.s.alloc.storage, sizeof g.snap.alloc, g, fnO, fnR, 0x41 + iter, tagged("allocpool"));
    expectNorm(c, g.snap.point, g.s.point.storage, sizeof g.snap.point, g, fnO, fnR, 0x31, tagged("pointpool"));
    expectNorm(c, g.snap.node, g.s.node.storage, sizeof g.snap.node, g, fnO, fnR, 0x47, tagged("nodepool"));
    expectNorm(c, g.snap.patrol, g.s.patrol.storage, sizeof g.snap.patrol, g, fnO, fnR, 0x59, tagged("patrolpool"));
    c.expectMem(g.snap.taskFlags, g.s.task.flags, sizeof g.snap.taskFlags, tagged("taskflags"));
    c.expectMem(g.snap.allocFlags, g.s.alloc.flags, sizeof g.snap.allocFlags, tagged("allocflags"));
    c.expectMem(g.snap.pointFlags, g.s.point.flags, sizeof g.snap.pointFlags, tagged("pointflags"));
    c.expectMem(g.snap.nodeFlags, g.s.node.flags, sizeof g.snap.nodeFlags, tagged("nodeflags"));
    c.expectMem(g.snap.patrolFlags, g.s.patrol.flags, sizeof g.snap.patrolFlags, tagged("patrolflags"));
    c.expectEq<int>(g.snap.taskFree, g.s.task.pool.freeIndex, tagged("taskfree"));
    c.expectEq<int>(g.snap.allocFree, g.s.alloc.pool.freeIndex, tagged("allocfree"));
    c.expectEq<int>(g.snap.pointFree, g.s.point.pool.freeIndex, tagged("pointfree"));
    c.expectEq<int>(g.snap.nodeFree, g.s.node.pool.freeIndex, tagged("nodefree"));
    c.expectEq<int>(g.snap.patrolFree, g.s.patrol.pool.freeIndex, tagged("patrolfree"));
    for (int i = 0; i < 12; ++i) {
        c.expectMem(g.snap.sharedFlags[i], g.s.sharedFlags[i], 64, tagged("sharedflags"));
        c.expectEq<int>(g.snap.sharedFree[i], g.s.shared[i].freeIndex, tagged("sharedfree"));
    }
    long nextO[64], nextR[64], refO[64], refR[64];
    for (int i = 0; i < 64; ++i) {
        nextO[i] = ptrClass(g.s, g.snap.nodes[i].next);
        nextR[i] = ptrClass(g.s, g.s.nodes[i].next);
        refO[i] = ptrClass(g.s, g.snap.nodes[i].ref);
        refR[i] = ptrClass(g.s, g.s.nodes[i].ref);
    }
    c.expectMem(nextO, nextR, sizeof nextO, tagged("refnext"));
    c.expectMem(refO, refR, sizeof refO, tagged("refref"));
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
        ok = ptrClass(g.s, o.d0Seq[i]) == ptrClass(g.s, r.d0Seq[i]) &&
             ptrClass(g.s, o.stopSeq[i]) == ptrClass(g.s, r.stopSeq[i]);
    c.check(ok, what);
}

// kind: 0 (CPed*), 1 (int, CPed*), 2 (int), 3 (CPed*, int),
//       4 (int, CPed*, bool)
struct Entry { const char* sym; const char* vtable; int kind; };

void runEntry(dt::Ctx& c, const Entry& e, Guards& g, int laneMode = 0) {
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
            g.reset(iter, laneMode);
            void* vt = origSide ? ovt : rvt;
            put<void*>(g.s.objBuf, 0,
                       vt ? static_cast<unsigned char*>(vt) + 0x10
                          : static_cast<void*>(g_fakeVtable));
            put<void*>(g.s.objBuf, 0x08, g.s.subBuf); // m_pParent
            put<void*>(g.s.objBuf, 0x10, g.s.subBuf); // m_pSubTask
            put<void*>(g.s.subBuf, 0x08, g.s.objBuf);
            g_rec.reset();
            void* fn = origSide ? fnO : fnR;
            void* ret = nullptr;
            switch (e.kind) {
            case 0:
                ret = reinterpret_cast<void* (*)(void*, void*)>(fn)(
                    g.s.objBuf, g.s.pedBuf);
                break;
            case 1:
                ret = reinterpret_cast<void* (*)(void*, int, void*)>(fn)(
                    g.s.objBuf, kCreateArg[iter], g.s.pedBuf);
                break;
            case 2:
                ret = reinterpret_cast<void* (*)(void*, int)>(fn)(
                    g.s.objBuf, kCreateArg[iter]);
                break;
            case 3:
                ret = reinterpret_cast<void* (*)(void*, void*, int)>(fn)(
                    g.s.objBuf, g.s.pedBuf, kCreateArg[iter]);
                break;
            default:
                ret = reinterpret_cast<void* (*)(void*, int, void*, bool)>(
                    fn)(g.s.objBuf, kCreateArg[iter], g.s.pedBuf, iter & 1);
                break;
            }
            if (origSide) {
                retO = ret; recO = g_rec;
                g.snapshot();
            } else { retR = ret; recR = g_rec; }
        }
        c.expectEq<long>(ptrClass(g.s, retO), ptrClass(g.s, retR), e.sym);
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

DT_TEST(tasks_wave9, tasks_w9_first_0_e0,
        "_ZN21CTaskComplexArrestPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p0,
        "_ZN21CTaskComplexArrestPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s0,
        "_ZN21CTaskComplexArrestPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_e1,
        "_ZN32CTaskComplexAttractorPartnerWait18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p1,
        "_ZN32CTaskComplexAttractorPartnerWait18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s1,
        "_ZN32CTaskComplexAttractorPartnerWait18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_e2,
        "_ZN23CTaskComplexAvoidEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p2,
        "_ZN23CTaskComplexAvoidEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s2,
        "_ZN23CTaskComplexAvoidEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_e3,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p3,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s3,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_e4,
        "_ZN21CTaskComplexBeInGroup18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p4,
        "_ZN21CTaskComplexBeInGroup18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s4,
        "_ZN21CTaskComplexBeInGroup18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_e5,
        "_ZN19CTaskComplexBeStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p5,
        "_ZN19CTaskComplexBeStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s5,
        "_ZN19CTaskComplexBeStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_e6,
        "_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p6,
        "_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s6,
        "_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_e7,
        "_ZN31CTaskComplexCarSlowBeDraggedOut18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_p7,
        "_ZN31CTaskComplexCarSlowBeDraggedOut18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_0_s7,
        "_ZN31CTaskComplexCarSlowBeDraggedOut18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e0,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p0,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s0,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e1,
        "_ZN16CTaskComplexChat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p1,
        "_ZN16CTaskComplexChat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s1,
        "_ZN16CTaskComplexChat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e2,
        "_ZN20CTaskComplexCopInCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p2,
        "_ZN20CTaskComplexCopInCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s2,
        "_ZN20CTaskComplexCopInCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e3,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p3,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s3,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e4,
        "_ZN22CTaskComplexDestroyCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p4,
        "_ZN22CTaskComplexDestroyCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s4,
        "_ZN22CTaskComplexDestroyCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e5,
        "_ZN27CTaskComplexDestroyCarArmed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p5,
        "_ZN27CTaskComplexDestroyCarArmed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s5,
        "_ZN27CTaskComplexDestroyCarArmed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e6,
        "_ZN27CTaskComplexDestroyCarMelee18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p6,
        "_ZN27CTaskComplexDestroyCarMelee18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s6,
        "_ZN27CTaskComplexDestroyCarMelee18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_e7,
        "_ZN15CTaskComplexDie18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_p7,
        "_ZN15CTaskComplexDie18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_1_s7,
        "_ZN15CTaskComplexDie18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e0,
        "_ZN20CTaskComplexDieInCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p0,
        "_ZN20CTaskComplexDieInCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s0,
        "_ZN20CTaskComplexDieInCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e1,
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p1,
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s1,
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e2,
        "_ZN26CTaskComplexDragPedFromCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p2,
        "_ZN26CTaskComplexDragPedFromCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s2,
        "_ZN26CTaskComplexDragPedFromCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e3,
        "_ZN26CTaskComplexDriveFireTruck18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p3,
        "_ZN26CTaskComplexDriveFireTruck18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s3,
        "_ZN26CTaskComplexDriveFireTruck18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e4,
        "_ZN27CTaskComplexDrivePointRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p4,
        "_ZN27CTaskComplexDrivePointRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s4,
        "_ZN27CTaskComplexDrivePointRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e5,
        "_ZN31CTaskComplexEnterAnyCarAsDriver18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p5,
        "_ZN31CTaskComplexEnterAnyCarAsDriver18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s5,
        "_ZN31CTaskComplexEnterAnyCarAsDriver18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e6,
        "_ZN29CTaskComplexEnterBoatAsDriver18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p6,
        "_ZN29CTaskComplexEnterBoatAsDriver18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s6,
        "_ZN29CTaskComplexEnterBoatAsDriver18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_e7,
        "_ZN20CTaskComplexEnterCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_p7,
        "_ZN20CTaskComplexEnterCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_2_s7,
        "_ZN20CTaskComplexEnterCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e0,
        "_ZN33CTaskComplexEnterCarAsDriverTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p0,
        "_ZN33CTaskComplexEnterCarAsDriverTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s0,
        "_ZN33CTaskComplexEnterCarAsDriverTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e1,
        "_ZN36CTaskComplexEnterCarAsPassengerTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p1,
        "_ZN36CTaskComplexEnterCarAsPassengerTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s1,
        "_ZN36CTaskComplexEnterCarAsPassengerTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e2,
        "_ZN35CTaskComplexEnterCarAsPassengerWait18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p2,
        "_ZN35CTaskComplexEnterCarAsPassengerWait18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s2,
        "_ZN35CTaskComplexEnterCarAsPassengerWait18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e3,
        "_ZN24CTaskComplexEvasiveCower18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p3,
        "_ZN24CTaskComplexEvasiveCower18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s3,
        "_ZN24CTaskComplexEvasiveCower18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e4,
        "_ZN31CTaskComplexEvasiveDiveAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p4,
        "_ZN31CTaskComplexEvasiveDiveAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s4,
        "_ZN31CTaskComplexEvasiveDiveAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e5,
        "_ZN23CTaskComplexEvasiveStep18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p5,
        "_ZN23CTaskComplexEvasiveStep18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s5,
        "_ZN23CTaskComplexEvasiveStep18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e6,
        "_ZN32CTaskComplexExtinguishFireOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p6,
        "_ZN32CTaskComplexExtinguishFireOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s6,
        "_ZN32CTaskComplexExtinguishFireOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_e7,
        "_ZN27CTaskComplexExtinguishFires18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_p7,
        "_ZN27CTaskComplexExtinguishFires18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_3_s7,
        "_ZN27CTaskComplexExtinguishFires18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e0,
        "_ZN18CTaskComplexFacial18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p0,
        "_ZN18CTaskComplexFacial18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s0,
        "_ZN18CTaskComplexFacial18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e1,
        "_ZN24CTaskComplexFallAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p1,
        "_ZN24CTaskComplexFallAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s1,
        "_ZN24CTaskComplexFallAndGetUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e2,
        "_ZN27CTaskComplexFallAndStayDown18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p2,
        "_ZN27CTaskComplexFallAndStayDown18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s2,
        "_ZN27CTaskComplexFallAndStayDown18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e3,
        "_ZN23CTaskComplexFallToDeath18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p3,
        "_ZN23CTaskComplexFallToDeath18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s3,
        "_ZN23CTaskComplexFallToDeath18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e4,
        "_ZN24CTaskComplexFleeAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p4,
        "_ZN24CTaskComplexFleeAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s4,
        "_ZN24CTaskComplexFleeAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e5,
        "_ZN22CTaskComplexFleeEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p5,
        "_ZN22CTaskComplexFleeEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s5,
        "_ZN22CTaskComplexFleeEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e6,
        "_ZN21CTaskComplexFleePoint18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p6,
        "_ZN21CTaskComplexFleePoint18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s6,
        "_ZN21CTaskComplexFleePoint18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_e7,
        "_ZN24CTaskComplexFleeShooting18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_p7,
        "_ZN24CTaskComplexFleeShooting18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_4_s7,
        "_ZN24CTaskComplexFleeShooting18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e0,
        "_ZN32CTaskComplexFollowLeaderAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p0,
        "_ZN32CTaskComplexFollowLeaderAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s0,
        "_ZN32CTaskComplexFollowLeaderAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e1,
        "_ZN35CTaskComplexFollowLeaderInFormation18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p1,
        "_ZN35CTaskComplexFollowLeaderInFormation18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s1,
        "_ZN35CTaskComplexFollowLeaderInFormation18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e2,
        "_ZN27CTaskComplexFollowNodeRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p2,
        "_ZN27CTaskComplexFollowNodeRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s2,
        "_ZN27CTaskComplexFollowNodeRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e3,
        "_ZN35CTaskComplexFollowNodeRouteShooting18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p3,
        "_ZN35CTaskComplexFollowNodeRouteShooting18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s3,
        "_ZN35CTaskComplexFollowNodeRouteShooting18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e4,
        "_ZN29CTaskComplexFollowPatrolRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p4,
        "_ZN29CTaskComplexFollowPatrolRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s4,
        "_ZN29CTaskComplexFollowPatrolRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e5,
        "_ZN30CTaskComplexFollowPedFootsteps18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p5,
        "_ZN30CTaskComplexFollowPedFootsteps18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s5,
        "_ZN30CTaskComplexFollowPedFootsteps18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e6,
        "_ZN28CTaskComplexFollowPointRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p6,
        "_ZN28CTaskComplexFollowPointRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s6,
        "_ZN28CTaskComplexFollowPointRoute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_e7,
        "_ZN24CTaskComplexGangFollower18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_p7,
        "_ZN24CTaskComplexGangFollower18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_5_s7,
        "_ZN24CTaskComplexGangFollower18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e0,
        "_ZN27CTaskComplexGangJoinRespond18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p0,
        "_ZN27CTaskComplexGangJoinRespond18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s0,
        "_ZN27CTaskComplexGangJoinRespond18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e1,
        "_ZN25CTaskComplexGetOnBoatSeat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p1,
        "_ZN25CTaskComplexGetOnBoatSeat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s1,
        "_ZN25CTaskComplexGetOnBoatSeat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e2,
        "_ZN30CTaskComplexGetUpAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p2,
        "_ZN30CTaskComplexGetUpAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s2,
        "_ZN30CTaskComplexGetUpAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e3,
        "_ZN26CTaskComplexGoPickUpEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p3,
        "_ZN26CTaskComplexGoPickUpEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s3,
        "_ZN26CTaskComplexGoPickUpEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e4,
        "_ZN25CTaskComplexGoToAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p4,
        "_ZN25CTaskComplexGoToAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s4,
        "_ZN25CTaskComplexGoToAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e5,
        "_ZN33CTaskComplexGoToBoatSteeringWheel18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p5,
        "_ZN33CTaskComplexGoToBoatSteeringWheel18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s5,
        "_ZN33CTaskComplexGoToBoatSteeringWheel18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e6,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p6,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s6,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_e7,
        "_ZN27CTaskComplexGoToPointAiming18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_p7,
        "_ZN27CTaskComplexGoToPointAiming18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_6_s7,
        "_ZN27CTaskComplexGoToPointAiming18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e0,
        "_ZN34CTaskComplexGoToPointAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p0,
        "_ZN34CTaskComplexGoToPointAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s0,
        "_ZN34CTaskComplexGoToPointAndStandStill18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e1,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p1,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s1,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e2,
        "_ZN39CTaskComplexGoToPointAndStandStillTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p2,
        "_ZN39CTaskComplexGoToPointAndStandStillTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s2,
        "_ZN39CTaskComplexGoToPointAndStandStillTimed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e3,
        "_ZN29CTaskComplexGoToPointAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p3,
        "_ZN29CTaskComplexGoToPointAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s3,
        "_ZN29CTaskComplexGoToPointAnyMeans18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e4,
        "_ZN27CTaskComplexGotoDoorAndOpen18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p4,
        "_ZN27CTaskComplexGotoDoorAndOpen18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s4,
        "_ZN27CTaskComplexGotoDoorAndOpen18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e5,
        "_ZN28CTaskComplexHitByGunResponse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p5,
        "_ZN28CTaskComplexHitByGunResponse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s5,
        "_ZN28CTaskComplexHitByGunResponse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e6,
        "_ZN25CTaskComplexHitPedWithCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p6,
        "_ZN25CTaskComplexHitPedWithCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s6,
        "_ZN25CTaskComplexHitPedWithCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_e7,
        "_ZN23CTaskComplexHitResponse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_p7,
        "_ZN23CTaskComplexHitResponse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_7_s7,
        "_ZN23CTaskComplexHitResponse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e0,
        "_ZN24CTaskComplexInAirAndLand18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[64], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p0,
        "_ZN24CTaskComplexInAirAndLand18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[64], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s0,
        "_ZN24CTaskComplexInAirAndLand18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[64], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e1,
        "_ZN19CTaskComplexInWater18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p1,
        "_ZN19CTaskComplexInWater18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s1,
        "_ZN19CTaskComplexInWater18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e2,
        "_ZN30CTaskComplexInvestigateDeadPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p2,
        "_ZN30CTaskComplexInvestigateDeadPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s2,
        "_ZN30CTaskComplexInvestigateDeadPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e3,
        "_ZN34CTaskComplexInvestigateDisturbance18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[67], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p3,
        "_ZN34CTaskComplexInvestigateDisturbance18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[67], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s3,
        "_ZN34CTaskComplexInvestigateDisturbance18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[67], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e4,
        "_ZN16CTaskComplexJump18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p4,
        "_ZN16CTaskComplexJump18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s4,
        "_ZN16CTaskComplexJump18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e5,
        "_ZN26CTaskComplexKillAllThreats18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[69], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p5,
        "_ZN26CTaskComplexKillAllThreats18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[69], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s5,
        "_ZN26CTaskComplexKillAllThreats18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[69], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e6,
        "_ZN24CTaskComplexKillCriminal18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[70], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p6,
        "_ZN24CTaskComplexKillCriminal18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[70], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s6,
        "_ZN24CTaskComplexKillCriminal18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[70], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_e7,
        "_ZN27CTaskComplexKillPedFromBoat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_p7,
        "_ZN27CTaskComplexKillPedFromBoat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_8_s7,
        "_ZN27CTaskComplexKillPedFromBoat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e0,
        "_ZN30CTaskComplexKillPedGroupOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p0,
        "_ZN30CTaskComplexKillPedGroupOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s0,
        "_ZN30CTaskComplexKillPedGroupOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e1,
        "_ZN25CTaskComplexKillPedOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p1,
        "_ZN25CTaskComplexKillPedOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s1,
        "_ZN25CTaskComplexKillPedOnFoot18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e2,
        "_ZN30CTaskComplexKillPedOnFootArmed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p2,
        "_ZN30CTaskComplexKillPedOnFootArmed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s2,
        "_ZN30CTaskComplexKillPedOnFootArmed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e3,
        "_ZN30CTaskComplexKillPedOnFootMelee18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[75], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p3,
        "_ZN30CTaskComplexKillPedOnFootMelee18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[75], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s3,
        "_ZN30CTaskComplexKillPedOnFootMelee18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[75], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e4,
        "_ZN32CTaskComplexKillPedOnFootStealth18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[76], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p4,
        "_ZN32CTaskComplexKillPedOnFootStealth18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[76], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s4,
        "_ZN32CTaskComplexKillPedOnFootStealth18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[76], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e5,
        "_ZN23CTaskComplexLeaveAnyCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[77], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p5,
        "_ZN23CTaskComplexLeaveAnyCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[77], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s5,
        "_ZN23CTaskComplexLeaveAnyCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[77], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e6,
        "_ZN21CTaskComplexLeaveBoat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p6,
        "_ZN21CTaskComplexLeaveBoat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s6,
        "_ZN21CTaskComplexLeaveBoat18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_e7,
        "_ZN20CTaskComplexLeaveCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[79], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_p7,
        "_ZN20CTaskComplexLeaveCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[79], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_9_s7,
        "_ZN20CTaskComplexLeaveCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[79], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_10,
        "_ZN26CTaskComplexLeaveCarAndDie18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexLeaveCarAndFlee18CreateFirstSubTaskEP4CPed",
        "_ZN29CTaskComplexLeaveCarAndWander18CreateFirstSubTaskEP4CPed",
        "_ZN35CTaskComplexLeaveCarAsPassengerWait18CreateFirstSubTaskEP4CPed",
        "_ZN32CTaskComplexMedicTreatInjuredPed18CreateFirstSubTaskEP4CPed",
        "_ZN27CTaskComplexMoveBackAndJump18CreateFirstSubTaskEP4CPed",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading18CreateFirstSubTaskEP4CPed",
        "_ZN18CTaskComplexOnFire18CreateFirstSubTaskEP4CPed"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 80; i < 88; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e0,
        "_ZN19CTaskComplexPartner18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p0,
        "_ZN19CTaskComplexPartner18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s0,
        "_ZN19CTaskComplexPartner18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e1,
        "_ZN23CTaskComplexPartnerDeal18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p1,
        "_ZN23CTaskComplexPartnerDeal18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s1,
        "_ZN23CTaskComplexPartnerDeal18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e2,
        "_ZN24CTaskComplexPartnerGreet18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p2,
        "_ZN24CTaskComplexPartnerGreet18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s2,
        "_ZN24CTaskComplexPartnerGreet18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e3,
        "_ZN22CTaskComplexPassObject18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p3,
        "_ZN22CTaskComplexPassObject18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s3,
        "_ZN22CTaskComplexPassObject18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e4,
        "_ZN30CTaskComplexPlayHandSignalAnim18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p4,
        "_ZN30CTaskComplexPlayHandSignalAnim18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s4,
        "_ZN30CTaskComplexPlayHandSignalAnim18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e5,
        "_ZN25CTaskComplexPolicePursuit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p5,
        "_ZN25CTaskComplexPolicePursuit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s5,
        "_ZN25CTaskComplexPolicePursuit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e6,
        "_ZN26CTaskComplexPresentIDToCop18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p6,
        "_ZN26CTaskComplexPresentIDToCop18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s6,
        "_ZN26CTaskComplexPresentIDToCop18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_e7,
        "_ZN29CTaskComplexProstituteSolicit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_p7,
        "_ZN29CTaskComplexProstituteSolicit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_11_s7,
        "_ZN29CTaskComplexProstituteSolicit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e0,
        "_ZN25CTaskComplexReactToAttack18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p0,
        "_ZN25CTaskComplexReactToAttack18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s0,
        "_ZN25CTaskComplexReactToAttack18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e1,
        "_ZN29CTaskComplexReactToGunAimedAt18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p1,
        "_ZN29CTaskComplexReactToGunAimedAt18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s1,
        "_ZN29CTaskComplexReactToGunAimedAt18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e2,
        "_ZN20CTaskComplexRoadRage18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p2,
        "_ZN20CTaskComplexRoadRage18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s2,
        "_ZN20CTaskComplexRoadRage18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e3,
        "_ZN32CTaskComplexScreamInCarThenLeave18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p3,
        "_ZN32CTaskComplexScreamInCarThenLeave18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s3,
        "_ZN32CTaskComplexScreamInCarThenLeave18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e4,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p4,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s4,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e5,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p5,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s5,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e6,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p6,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s6,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_e7,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_p7,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_12_s7,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e0,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p0,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s0,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e1,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p1,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s1,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e2,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p2,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s2,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e3,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p3,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s3,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e4,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p4,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s4,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e5,
        "_ZN28CTaskComplexSeekEntityAiming18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p5,
        "_ZN28CTaskComplexSeekEntityAiming18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s5,
        "_ZN28CTaskComplexSeekEntityAiming18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e6,
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p6,
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s6,
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_e7,
        "_ZN24CTaskComplexShuffleSeats18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_p7,
        "_ZN24CTaskComplexShuffleSeats18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_13_s7,
        "_ZN24CTaskComplexShuffleSeats18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e0,
        "_ZN23CTaskComplexSignalAtPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p0,
        "_ZN23CTaskComplexSignalAtPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s0,
        "_ZN23CTaskComplexSignalAtPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e1,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p1,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s1,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e2,
        "_ZN27CTaskComplexSmartFleeEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p2,
        "_ZN27CTaskComplexSmartFleeEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s2,
        "_ZN27CTaskComplexSmartFleeEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e3,
        "_ZN26CTaskComplexSmartFleePoint18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p3,
        "_ZN26CTaskComplexSmartFleePoint18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s3,
        "_ZN26CTaskComplexSmartFleePoint18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e4,
        "_ZN22CTaskComplexStareAtPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p4,
        "_ZN22CTaskComplexStareAtPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s4,
        "_ZN22CTaskComplexStareAtPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e5,
        "_ZN20CTaskComplexStealCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p5,
        "_ZN20CTaskComplexStealCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s5,
        "_ZN20CTaskComplexStealCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e6,
        "_ZN22CTaskComplexStuckInAir18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p6,
        "_ZN22CTaskComplexStuckInAir18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s6,
        "_ZN22CTaskComplexStuckInAir18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_e7,
        "_ZN20CTaskComplexSunbathe18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_p7,
        "_ZN20CTaskComplexSunbathe18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_14_s7,
        "_ZN20CTaskComplexSunbathe18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e0,
        "_ZN23CTaskComplexTrackEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p0,
        "_ZN23CTaskComplexTrackEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s0,
        "_ZN23CTaskComplexTrackEntity18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e1,
        "_ZN25CTaskComplexTreatAccident18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p1,
        "_ZN25CTaskComplexTreatAccident18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s1,
        "_ZN25CTaskComplexTreatAccident18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e2,
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p2,
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s2,
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e3,
        "_ZN24CTaskComplexUseAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p3,
        "_ZN24CTaskComplexUseAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s3,
        "_ZN24CTaskComplexUseAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e4,
        "_ZN31CTaskComplexUseAttractorPartner18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p4,
        "_ZN31CTaskComplexUseAttractorPartner18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s4,
        "_ZN31CTaskComplexUseAttractorPartner18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e5,
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p5,
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s5,
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e6,
        "_ZN21CTaskComplexUseEffect18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p6,
        "_ZN21CTaskComplexUseEffect18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s6,
        "_ZN21CTaskComplexUseEffect18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_e7,
        "_ZN24CTaskComplexUseEntryExit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_p7,
        "_ZN24CTaskComplexUseEntryExit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_15_s7,
        "_ZN24CTaskComplexUseEntryExit18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e0,
        "_ZN22CTaskComplexUseGoggles18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p0,
        "_ZN22CTaskComplexUseGoggles18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s0,
        "_ZN22CTaskComplexUseGoggles18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e1,
        "_ZN26CTaskComplexUseMobilePhone18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p1,
        "_ZN26CTaskComplexUseMobilePhone18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s1,
        "_ZN26CTaskComplexUseMobilePhone18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e2,
        "_ZN30CTaskComplexUsePairedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p2,
        "_ZN30CTaskComplexUsePairedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s2,
        "_ZN30CTaskComplexUsePairedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e3,
        "_ZN32CTaskComplexUseScriptedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p3,
        "_ZN32CTaskComplexUseScriptedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s3,
        "_ZN32CTaskComplexUseScriptedAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e4,
        "_ZN28CTaskComplexUseScriptedBrain18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p4,
        "_ZN28CTaskComplexUseScriptedBrain18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s4,
        "_ZN28CTaskComplexUseScriptedBrain18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e5,
        "_ZN23CTaskComplexUseSequence18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p5,
        "_ZN23CTaskComplexUseSequence18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s5,
        "_ZN23CTaskComplexUseSequence18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e6,
        "_ZN23CTaskComplexUseSwatRope18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p6,
        "_ZN23CTaskComplexUseSwatRope18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s6,
        "_ZN23CTaskComplexUseSwatRope18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_e7,
        "_ZN26CTaskComplexUseWaterCannon18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_p7,
        "_ZN26CTaskComplexUseWaterCannon18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_16_s7,
        "_ZN26CTaskComplexUseWaterCannon18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e0,
        "_ZN27CTaskComplexWaitAtAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p0,
        "_ZN27CTaskComplexWaitAtAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s0,
        "_ZN27CTaskComplexWaitAtAttractor18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e1,
        "_ZN25CTaskComplexWaitForBackup18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p1,
        "_ZN25CTaskComplexWaitForBackup18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s1,
        "_ZN25CTaskComplexWaitForBackup18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e2,
        "_ZN22CTaskComplexWaitForBus18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p2,
        "_ZN22CTaskComplexWaitForBus18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s2,
        "_ZN22CTaskComplexWaitForBus18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e3,
        "_ZN29CTaskComplexWaitForDryWeather18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p3,
        "_ZN29CTaskComplexWaitForDryWeather18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s3,
        "_ZN29CTaskComplexWaitForDryWeather18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e4,
        "_ZN22CTaskComplexWaitForPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p4,
        "_ZN22CTaskComplexWaitForPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s4,
        "_ZN22CTaskComplexWaitForPed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e5,
        "_ZN28CTaskComplexWalkAlongsidePed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p5,
        "_ZN28CTaskComplexWalkAlongsidePed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s5,
        "_ZN28CTaskComplexWalkAlongsidePed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e6,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p6,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s6,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_e7,
        "_ZN24CTaskComplexWalkRoundCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_p7,
        "_ZN24CTaskComplexWalkRoundCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_17_s7,
        "_ZN24CTaskComplexWalkRoundCar18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e0,
        "_ZN25CTaskComplexWalkRoundFire18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p0,
        "_ZN25CTaskComplexWalkRoundFire18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s0,
        "_ZN25CTaskComplexWalkRoundFire18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e1,
        "_ZN27CTaskComplexWalkRoundObject18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p1,
        "_ZN27CTaskComplexWalkRoundObject18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s1,
        "_ZN27CTaskComplexWalkRoundObject18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e2,
        "_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p2,
        "_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s2,
        "_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e3,
        "_ZN21CTaskComplexWanderCop18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p3,
        "_ZN21CTaskComplexWanderCop18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s3,
        "_ZN21CTaskComplexWanderCop18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e4,
        "_ZN28CTaskComplexWanderProstitute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p4,
        "_ZN28CTaskComplexWanderProstitute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s4,
        "_ZN28CTaskComplexWanderProstitute18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e5,
        "_ZN18CTaskGangHasslePed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p5,
        "_ZN18CTaskGangHasslePed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s5,
        "_ZN18CTaskGangHasslePed18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e6,
        "_ZN22CTaskGangHassleVehicle18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p6,
        "_ZN22CTaskGangHassleVehicle18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s6,
        "_ZN22CTaskGangHassleVehicle18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_e7,
        "_ZN23CTaskGoToVehicleAndLean18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_p7,
        "_ZN23CTaskGoToVehicleAndLean18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_18_s7,
        "_ZN23CTaskGoToVehicleAndLean18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_e0,
        "_ZN22CTaskInteriorBeInHouse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_p0,
        "_ZN22CTaskInteriorBeInHouse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_s0,
        "_ZN22CTaskInteriorBeInHouse18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_e1,
        "_ZN23CTaskInteriorBeInOffice18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_p1,
        "_ZN23CTaskInteriorBeInOffice18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_s1,
        "_ZN23CTaskInteriorBeInOffice18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_e2,
        "_ZN21CTaskInteriorGoToInfo18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_p2,
        "_ZN21CTaskInteriorGoToInfo18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_s2,
        "_ZN21CTaskInteriorGoToInfo18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_e3,
        "_ZN23CTaskInteriorShopKeeper18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_p3,
        "_ZN23CTaskInteriorShopKeeper18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_s3,
        "_ZN23CTaskInteriorShopKeeper18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_e4,
        "_ZN20CTaskInteriorUseInfo18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_p4,
        "_ZN20CTaskInteriorUseInfo18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_first_19_s4,
        "_ZN20CTaskInteriorUseInfo18CreateFirstSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e0,
        "_ZN21CTaskComplexArrestPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p0,
        "_ZN21CTaskComplexArrestPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s0,
        "_ZN21CTaskComplexArrestPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e1,
        "_ZN23CTaskComplexAvoidEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p1,
        "_ZN23CTaskComplexAvoidEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s1,
        "_ZN23CTaskComplexAvoidEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e2,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p2,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s2,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e3,
        "_ZN22CTaskComplexBeInCouple17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p3,
        "_ZN22CTaskComplexBeInCouple17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s3,
        "_ZN22CTaskComplexBeInCouple17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e4,
        "_ZN21CTaskComplexBeInGroup17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p4,
        "_ZN21CTaskComplexBeInGroup17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s4,
        "_ZN21CTaskComplexBeInGroup17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e5,
        "_ZN19CTaskComplexBeStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p5,
        "_ZN19CTaskComplexBeStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s5,
        "_ZN19CTaskComplexBeStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e6,
        "_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p6,
        "_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s6,
        "_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_e7,
        "_ZN31CTaskComplexCarSlowBeDraggedOut17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_p7,
        "_ZN31CTaskComplexCarSlowBeDraggedOut17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_0_s7,
        "_ZN31CTaskComplexCarSlowBeDraggedOut17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e0,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p0,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s0,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e1,
        "_ZN20CTaskComplexCopInCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p1,
        "_ZN20CTaskComplexCopInCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s1,
        "_ZN20CTaskComplexCopInCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e2,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p2,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s2,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e3,
        "_ZN22CTaskComplexDestroyCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p3,
        "_ZN22CTaskComplexDestroyCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s3,
        "_ZN22CTaskComplexDestroyCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e4,
        "_ZN27CTaskComplexDestroyCarArmed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p4,
        "_ZN27CTaskComplexDestroyCarArmed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s4,
        "_ZN27CTaskComplexDestroyCarArmed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e5,
        "_ZN27CTaskComplexDestroyCarMelee17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p5,
        "_ZN27CTaskComplexDestroyCarMelee17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s5,
        "_ZN27CTaskComplexDestroyCarMelee17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e6,
        "_ZN15CTaskComplexDie17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p6,
        "_ZN15CTaskComplexDie17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s6,
        "_ZN15CTaskComplexDie17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_e7,
        "_ZN20CTaskComplexDieInCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_p7,
        "_ZN20CTaskComplexDieInCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_1_s7,
        "_ZN20CTaskComplexDieInCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e0,
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p0,
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s0,
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e1,
        "_ZN26CTaskComplexDriveFireTruck17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p1,
        "_ZN26CTaskComplexDriveFireTruck17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s1,
        "_ZN26CTaskComplexDriveFireTruck17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e2,
        "_ZN27CTaskComplexDrivePointRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p2,
        "_ZN27CTaskComplexDrivePointRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s2,
        "_ZN27CTaskComplexDrivePointRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e3,
        "_ZN29CTaskComplexEnterBoatAsDriver17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p3,
        "_ZN29CTaskComplexEnterBoatAsDriver17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s3,
        "_ZN29CTaskComplexEnterBoatAsDriver17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e4,
        "_ZN20CTaskComplexEnterCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p4,
        "_ZN20CTaskComplexEnterCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s4,
        "_ZN20CTaskComplexEnterCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e5,
        "_ZN35CTaskComplexEnterCarAsPassengerWait17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p5,
        "_ZN35CTaskComplexEnterCarAsPassengerWait17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s5,
        "_ZN35CTaskComplexEnterCarAsPassengerWait17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e6,
        "_ZN24CTaskComplexEvasiveCower17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p6,
        "_ZN24CTaskComplexEvasiveCower17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s6,
        "_ZN24CTaskComplexEvasiveCower17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_e7,
        "_ZN31CTaskComplexEvasiveDiveAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_p7,
        "_ZN31CTaskComplexEvasiveDiveAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_2_s7,
        "_ZN31CTaskComplexEvasiveDiveAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e0,
        "_ZN23CTaskComplexEvasiveStep17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p0,
        "_ZN23CTaskComplexEvasiveStep17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s0,
        "_ZN23CTaskComplexEvasiveStep17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e1,
        "_ZN32CTaskComplexExtinguishFireOnFoot17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p1,
        "_ZN32CTaskComplexExtinguishFireOnFoot17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s1,
        "_ZN32CTaskComplexExtinguishFireOnFoot17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e2,
        "_ZN27CTaskComplexExtinguishFires17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p2,
        "_ZN27CTaskComplexExtinguishFires17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s2,
        "_ZN27CTaskComplexExtinguishFires17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e3,
        "_ZN18CTaskComplexFacial17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p3,
        "_ZN18CTaskComplexFacial17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s3,
        "_ZN18CTaskComplexFacial17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e4,
        "_ZN24CTaskComplexFallAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p4,
        "_ZN24CTaskComplexFallAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s4,
        "_ZN24CTaskComplexFallAndGetUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e5,
        "_ZN23CTaskComplexFallToDeath17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p5,
        "_ZN23CTaskComplexFallToDeath17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s5,
        "_ZN23CTaskComplexFallToDeath17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e6,
        "_ZN24CTaskComplexFleeAnyMeans17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p6,
        "_ZN24CTaskComplexFleeAnyMeans17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s6,
        "_ZN24CTaskComplexFleeAnyMeans17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_e7,
        "_ZN21CTaskComplexFleePoint17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_p7,
        "_ZN21CTaskComplexFleePoint17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_3_s7,
        "_ZN21CTaskComplexFleePoint17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e0,
        "_ZN24CTaskComplexFleeShooting17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p0,
        "_ZN24CTaskComplexFleeShooting17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s0,
        "_ZN24CTaskComplexFleeShooting17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e1,
        "_ZN32CTaskComplexFollowLeaderAnyMeans17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p1,
        "_ZN32CTaskComplexFollowLeaderAnyMeans17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s1,
        "_ZN32CTaskComplexFollowLeaderAnyMeans17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e2,
        "_ZN35CTaskComplexFollowLeaderInFormation17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p2,
        "_ZN35CTaskComplexFollowLeaderInFormation17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s2,
        "_ZN35CTaskComplexFollowLeaderInFormation17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e3,
        "_ZN27CTaskComplexFollowNodeRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p3,
        "_ZN27CTaskComplexFollowNodeRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s3,
        "_ZN27CTaskComplexFollowNodeRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e4,
        "_ZN35CTaskComplexFollowNodeRouteShooting17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p4,
        "_ZN35CTaskComplexFollowNodeRouteShooting17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s4,
        "_ZN35CTaskComplexFollowNodeRouteShooting17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e5,
        "_ZN29CTaskComplexFollowPatrolRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[194], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p5,
        "_ZN29CTaskComplexFollowPatrolRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[194], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s5,
        "_ZN29CTaskComplexFollowPatrolRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[194], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e6,
        "_ZN30CTaskComplexFollowPedFootsteps17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[195], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p6,
        "_ZN30CTaskComplexFollowPedFootsteps17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[195], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s6,
        "_ZN30CTaskComplexFollowPedFootsteps17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[195], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_e7,
        "_ZN28CTaskComplexFollowPointRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[196], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_p7,
        "_ZN28CTaskComplexFollowPointRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[196], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_4_s7,
        "_ZN28CTaskComplexFollowPointRoute17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[196], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e0,
        "_ZN24CTaskComplexGangFollower17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[197], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p0,
        "_ZN24CTaskComplexGangFollower17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[197], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s0,
        "_ZN24CTaskComplexGangFollower17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[197], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e1,
        "_ZN27CTaskComplexGangJoinRespond17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[198], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p1,
        "_ZN27CTaskComplexGangJoinRespond17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[198], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s1,
        "_ZN27CTaskComplexGangJoinRespond17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[198], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e2,
        "_ZN22CTaskComplexGangLeader17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[199], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p2,
        "_ZN22CTaskComplexGangLeader17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[199], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s2,
        "_ZN22CTaskComplexGangLeader17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[199], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e3,
        "_ZN30CTaskComplexGetUpAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p3,
        "_ZN30CTaskComplexGetUpAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s3,
        "_ZN30CTaskComplexGetUpAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e4,
        "_ZN26CTaskComplexGoPickUpEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p4,
        "_ZN26CTaskComplexGoPickUpEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s4,
        "_ZN26CTaskComplexGoPickUpEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e5,
        "_ZN25CTaskComplexGoToAttractor17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p5,
        "_ZN25CTaskComplexGoToAttractor17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s5,
        "_ZN25CTaskComplexGoToAttractor17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e6,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p6,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s6,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_e7,
        "_ZN34CTaskComplexGoToPointAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_p7,
        "_ZN34CTaskComplexGoToPointAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_5_s7,
        "_ZN34CTaskComplexGoToPointAndStandStill17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_6,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading17CreateNextSubTaskEP4CPed",
        "_ZN29CTaskComplexGoToPointAnyMeans17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexGotoDoorAndOpen17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexHitPedWithCar17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexInAirAndLand17CreateNextSubTaskEP4CPed",
        "_ZN19CTaskComplexInWater17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexInvestigateDeadPed17CreateNextSubTaskEP4CPed",
        "_ZN34CTaskComplexInvestigateDisturbance17CreateNextSubTaskEP4CPed"
) {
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
        "_ZN30CTaskComplexKillPedOnFootMelee17CreateNextSubTaskEP4CPed"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 213; i < 221; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e0,
        "_ZN32CTaskComplexKillPedOnFootStealth17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p0,
        "_ZN32CTaskComplexKillPedOnFootStealth17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s0,
        "_ZN32CTaskComplexKillPedOnFootStealth17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e1,
        "_ZN20CTaskComplexLeaveCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p1,
        "_ZN20CTaskComplexLeaveCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s1,
        "_ZN20CTaskComplexLeaveCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e2,
        "_ZN27CTaskComplexLeaveCarAndFlee17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p2,
        "_ZN27CTaskComplexLeaveCarAndFlee17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s2,
        "_ZN27CTaskComplexLeaveCarAndFlee17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e3,
        "_ZN29CTaskComplexLeaveCarAndWander17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p3,
        "_ZN29CTaskComplexLeaveCarAndWander17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s3,
        "_ZN29CTaskComplexLeaveCarAndWander17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e4,
        "_ZN35CTaskComplexLeaveCarAsPassengerWait17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p4,
        "_ZN35CTaskComplexLeaveCarAsPassengerWait17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s4,
        "_ZN35CTaskComplexLeaveCarAsPassengerWait17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e5,
        "_ZN32CTaskComplexMedicTreatInjuredPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p5,
        "_ZN32CTaskComplexMedicTreatInjuredPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s5,
        "_ZN32CTaskComplexMedicTreatInjuredPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e6,
        "_ZN27CTaskComplexMoveBackAndJump17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p6,
        "_ZN27CTaskComplexMoveBackAndJump17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s6,
        "_ZN27CTaskComplexMoveBackAndJump17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_e7,
        "_ZN32CTaskComplexObserveTrafficLights17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_p7,
        "_ZN32CTaskComplexObserveTrafficLights17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_8_s7,
        "_ZN32CTaskComplexObserveTrafficLights17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e0,
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p0,
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s0,
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e1,
        "_ZN19CTaskComplexPartner17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p1,
        "_ZN19CTaskComplexPartner17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s1,
        "_ZN19CTaskComplexPartner17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e2,
        "_ZN22CTaskComplexPassObject17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p2,
        "_ZN22CTaskComplexPassObject17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s2,
        "_ZN22CTaskComplexPassObject17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e3,
        "_ZN26CTaskComplexPresentIDToCop17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p3,
        "_ZN26CTaskComplexPresentIDToCop17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s3,
        "_ZN26CTaskComplexPresentIDToCop17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e4,
        "_ZN29CTaskComplexProstituteSolicit17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p4,
        "_ZN29CTaskComplexProstituteSolicit17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s4,
        "_ZN29CTaskComplexProstituteSolicit17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e5,
        "_ZN29CTaskComplexReactToGunAimedAt17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p5,
        "_ZN29CTaskComplexReactToGunAimedAt17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s5,
        "_ZN29CTaskComplexReactToGunAimedAt17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e6,
        "_ZN20CTaskComplexRoadRage17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p6,
        "_ZN20CTaskComplexRoadRage17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s6,
        "_ZN20CTaskComplexRoadRage17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_e7,
        "_ZN32CTaskComplexScreamInCarThenLeave17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_p7,
        "_ZN32CTaskComplexScreamInCarThenLeave17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_9_s7,
        "_ZN32CTaskComplexScreamInCarThenLeave17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e0,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p0,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s0,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e1,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p1,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s1,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e2,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p2,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s2,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e3,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p3,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s3,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e4,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p4,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s4,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e5,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p5,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s5,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e6,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p6,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s6,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_e7,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_p7,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_10_s7,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e0,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p0,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s0,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e1,
        "_ZN28CTaskComplexSeekEntityAiming17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p1,
        "_ZN28CTaskComplexSeekEntityAiming17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s1,
        "_ZN28CTaskComplexSeekEntityAiming17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e2,
        "_ZN24CTaskComplexShuffleSeats17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p2,
        "_ZN24CTaskComplexShuffleSeats17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s2,
        "_ZN24CTaskComplexShuffleSeats17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e3,
        "_ZN23CTaskComplexSignalAtPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p3,
        "_ZN23CTaskComplexSignalAtPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s3,
        "_ZN23CTaskComplexSignalAtPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e4,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p4,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s4,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e5,
        "_ZN27CTaskComplexSmartFleeEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p5,
        "_ZN27CTaskComplexSmartFleeEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s5,
        "_ZN27CTaskComplexSmartFleeEntity17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e6,
        "_ZN26CTaskComplexSmartFleePoint17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p6,
        "_ZN26CTaskComplexSmartFleePoint17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s6,
        "_ZN26CTaskComplexSmartFleePoint17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_e7,
        "_ZN22CTaskComplexStareAtPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_p7,
        "_ZN22CTaskComplexStareAtPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_11_s7,
        "_ZN22CTaskComplexStareAtPed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_12,
        "_ZN20CTaskComplexStealCar17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexStuckInAir17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexSunbathe17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexTrackEntity17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexTreatAccident17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexUseAttractor17CreateNextSubTaskEP4CPed",
        "_ZN21CTaskComplexUseEffect17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexUseEntryExit17CreateNextSubTaskEP4CPed"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 253; i < 261; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e0,
        "_ZN22CTaskComplexUseGoggles17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p0,
        "_ZN22CTaskComplexUseGoggles17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s0,
        "_ZN22CTaskComplexUseGoggles17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e1,
        "_ZN26CTaskComplexUseMobilePhone17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p1,
        "_ZN26CTaskComplexUseMobilePhone17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s1,
        "_ZN26CTaskComplexUseMobilePhone17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e2,
        "_ZN30CTaskComplexUsePairedAttractor17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p2,
        "_ZN30CTaskComplexUsePairedAttractor17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s2,
        "_ZN30CTaskComplexUsePairedAttractor17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e3,
        "_ZN28CTaskComplexUseScriptedBrain17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p3,
        "_ZN28CTaskComplexUseScriptedBrain17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s3,
        "_ZN28CTaskComplexUseScriptedBrain17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e4,
        "_ZN23CTaskComplexUseSequence17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p4,
        "_ZN23CTaskComplexUseSequence17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s4,
        "_ZN23CTaskComplexUseSequence17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e5,
        "_ZN23CTaskComplexUseSwatRope17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p5,
        "_ZN23CTaskComplexUseSwatRope17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s5,
        "_ZN23CTaskComplexUseSwatRope17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e6,
        "_ZN25CTaskComplexWaitForBackup17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p6,
        "_ZN25CTaskComplexWaitForBackup17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s6,
        "_ZN25CTaskComplexWaitForBackup17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_e7,
        "_ZN22CTaskComplexWaitForBus17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_p7,
        "_ZN22CTaskComplexWaitForBus17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_13_s7,
        "_ZN22CTaskComplexWaitForBus17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e0,
        "_ZN29CTaskComplexWaitForDryWeather17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p0,
        "_ZN29CTaskComplexWaitForDryWeather17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s0,
        "_ZN29CTaskComplexWaitForDryWeather17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e1,
        "_ZN28CTaskComplexWalkAlongsidePed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p1,
        "_ZN28CTaskComplexWalkAlongsidePed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s1,
        "_ZN28CTaskComplexWalkAlongsidePed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e2,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p2,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s2,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e3,
        "_ZN24CTaskComplexWalkRoundCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p3,
        "_ZN24CTaskComplexWalkRoundCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s3,
        "_ZN24CTaskComplexWalkRoundCar17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e4,
        "_ZN27CTaskComplexWalkRoundObject17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p4,
        "_ZN27CTaskComplexWalkRoundObject17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s4,
        "_ZN27CTaskComplexWalkRoundObject17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e5,
        "_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p5,
        "_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s5,
        "_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e6,
        "_ZN21CTaskComplexWanderCop17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p6,
        "_ZN21CTaskComplexWanderCop17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s6,
        "_ZN21CTaskComplexWanderCop17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_e7,
        "_ZN18CTaskGangHasslePed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_p7,
        "_ZN18CTaskGangHasslePed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_14_s7,
        "_ZN18CTaskGangHasslePed17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_e0,
        "_ZN22CTaskGangHassleVehicle17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_p0,
        "_ZN22CTaskGangHassleVehicle17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_s0,
        "_ZN22CTaskGangHassleVehicle17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_e1,
        "_ZN23CTaskGoToVehicleAndLean17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_p1,
        "_ZN23CTaskGoToVehicleAndLean17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_s1,
        "_ZN23CTaskGoToVehicleAndLean17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_e2,
        "_ZN22CTaskInteriorBeInHouse17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_p2,
        "_ZN22CTaskInteriorBeInHouse17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_s2,
        "_ZN22CTaskInteriorBeInHouse17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_e3,
        "_ZN23CTaskInteriorBeInOffice17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_p3,
        "_ZN23CTaskInteriorBeInOffice17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_s3,
        "_ZN23CTaskInteriorBeInOffice17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_e4,
        "_ZN21CTaskInteriorGoToInfo17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_p4,
        "_ZN21CTaskInteriorGoToInfo17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_s4,
        "_ZN21CTaskInteriorGoToInfo17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_e5,
        "_ZN23CTaskInteriorShopKeeper17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_p5,
        "_ZN23CTaskInteriorShopKeeper17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_s5,
        "_ZN23CTaskInteriorShopKeeper17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_e6,
        "_ZN20CTaskInteriorUseInfo17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_p6,
        "_ZN20CTaskInteriorUseInfo17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_next_15_s6,
        "_ZN20CTaskInteriorUseInfo17CreateNextSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e0,
        "_ZN21CTaskComplexArrestPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p0,
        "_ZN21CTaskComplexArrestPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s0,
        "_ZN21CTaskComplexArrestPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e1,
        "_ZN23CTaskComplexAvoidEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p1,
        "_ZN23CTaskComplexAvoidEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s1,
        "_ZN23CTaskComplexAvoidEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e2,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p2,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s2,
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e3,
        "_ZN22CTaskComplexBeInCouple14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p3,
        "_ZN22CTaskComplexBeInCouple14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s3,
        "_ZN22CTaskComplexBeInCouple14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e4,
        "_ZN21CTaskComplexBeInGroup14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p4,
        "_ZN21CTaskComplexBeInGroup14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s4,
        "_ZN21CTaskComplexBeInGroup14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e5,
        "_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p5,
        "_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s5,
        "_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e6,
        "_ZN16CTaskComplexChat14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p6,
        "_ZN16CTaskComplexChat14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s6,
        "_ZN16CTaskComplexChat14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_e7,
        "_ZN20CTaskComplexCopInCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_p7,
        "_ZN20CTaskComplexCopInCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_0_s7,
        "_ZN20CTaskComplexCopInCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e0,
        "_ZN22CTaskComplexDestroyCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p0,
        "_ZN22CTaskComplexDestroyCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s0,
        "_ZN22CTaskComplexDestroyCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e1,
        "_ZN27CTaskComplexDestroyCarArmed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p1,
        "_ZN27CTaskComplexDestroyCarArmed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s1,
        "_ZN27CTaskComplexDestroyCarArmed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e2,
        "_ZN27CTaskComplexDestroyCarMelee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p2,
        "_ZN27CTaskComplexDestroyCarMelee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s2,
        "_ZN27CTaskComplexDestroyCarMelee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e3,
        "_ZN20CTaskComplexDieInCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p3,
        "_ZN20CTaskComplexDieInCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s3,
        "_ZN20CTaskComplexDieInCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e4,
        "_ZN26CTaskComplexDragPedFromCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p4,
        "_ZN26CTaskComplexDragPedFromCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s4,
        "_ZN26CTaskComplexDragPedFromCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e5,
        "_ZN26CTaskComplexDriveFireTruck14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p5,
        "_ZN26CTaskComplexDriveFireTruck14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s5,
        "_ZN26CTaskComplexDriveFireTruck14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e6,
        "_ZN20CTaskComplexEnterCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p6,
        "_ZN20CTaskComplexEnterCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s6,
        "_ZN20CTaskComplexEnterCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_e7,
        "_ZN33CTaskComplexEnterCarAsDriverTimed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_p7,
        "_ZN33CTaskComplexEnterCarAsDriverTimed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_1_s7,
        "_ZN33CTaskComplexEnterCarAsDriverTimed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e0,
        "_ZN36CTaskComplexEnterCarAsPassengerTimed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p0,
        "_ZN36CTaskComplexEnterCarAsPassengerTimed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s0,
        "_ZN36CTaskComplexEnterCarAsPassengerTimed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e1,
        "_ZN35CTaskComplexEnterCarAsPassengerWait14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p1,
        "_ZN35CTaskComplexEnterCarAsPassengerWait14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s1,
        "_ZN35CTaskComplexEnterCarAsPassengerWait14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e2,
        "_ZN27CTaskComplexExtinguishFires14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p2,
        "_ZN27CTaskComplexExtinguishFires14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s2,
        "_ZN27CTaskComplexExtinguishFires14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e3,
        "_ZN18CTaskComplexFacial14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p3,
        "_ZN18CTaskComplexFacial14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s3,
        "_ZN18CTaskComplexFacial14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e4,
        "_ZN23CTaskComplexFallToDeath14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p4,
        "_ZN23CTaskComplexFallToDeath14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s4,
        "_ZN23CTaskComplexFallToDeath14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e5,
        "_ZN24CTaskComplexFleeAnyMeans14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p5,
        "_ZN24CTaskComplexFleeAnyMeans14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s5,
        "_ZN24CTaskComplexFleeAnyMeans14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e6,
        "_ZN22CTaskComplexFleeEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p6,
        "_ZN22CTaskComplexFleeEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s6,
        "_ZN22CTaskComplexFleeEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_e7,
        "_ZN21CTaskComplexFleePoint14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_p7,
        "_ZN21CTaskComplexFleePoint14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_2_s7,
        "_ZN21CTaskComplexFleePoint14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e0,
        "_ZN24CTaskComplexFleeShooting14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p0,
        "_ZN24CTaskComplexFleeShooting14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s0,
        "_ZN24CTaskComplexFleeShooting14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e1,
        "_ZN32CTaskComplexFollowLeaderAnyMeans14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p1,
        "_ZN32CTaskComplexFollowLeaderAnyMeans14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s1,
        "_ZN32CTaskComplexFollowLeaderAnyMeans14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e2,
        "_ZN35CTaskComplexFollowLeaderInFormation14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p2,
        "_ZN35CTaskComplexFollowLeaderInFormation14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s2,
        "_ZN35CTaskComplexFollowLeaderInFormation14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e3,
        "_ZN27CTaskComplexFollowNodeRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p3,
        "_ZN27CTaskComplexFollowNodeRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s3,
        "_ZN27CTaskComplexFollowNodeRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e4,
        "_ZN35CTaskComplexFollowNodeRouteShooting14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p4,
        "_ZN35CTaskComplexFollowNodeRouteShooting14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s4,
        "_ZN35CTaskComplexFollowNodeRouteShooting14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e5,
        "_ZN29CTaskComplexFollowPatrolRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p5,
        "_ZN29CTaskComplexFollowPatrolRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s5,
        "_ZN29CTaskComplexFollowPatrolRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e6,
        "_ZN30CTaskComplexFollowPedFootsteps14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p6,
        "_ZN30CTaskComplexFollowPedFootsteps14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s6,
        "_ZN30CTaskComplexFollowPedFootsteps14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_e7,
        "_ZN28CTaskComplexFollowPointRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_p7,
        "_ZN28CTaskComplexFollowPointRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_3_s7,
        "_ZN28CTaskComplexFollowPointRoute14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e0,
        "_ZN24CTaskComplexGangFollower14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p0,
        "_ZN24CTaskComplexGangFollower14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s0,
        "_ZN24CTaskComplexGangFollower14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e1,
        "_ZN27CTaskComplexGangJoinRespond14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p1,
        "_ZN27CTaskComplexGangJoinRespond14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s1,
        "_ZN27CTaskComplexGangJoinRespond14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e2,
        "_ZN22CTaskComplexGangLeader14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p2,
        "_ZN22CTaskComplexGangLeader14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s2,
        "_ZN22CTaskComplexGangLeader14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e3,
        "_ZN26CTaskComplexGoPickUpEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p3,
        "_ZN26CTaskComplexGoPickUpEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s3,
        "_ZN26CTaskComplexGoPickUpEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e4,
        "_ZN33CTaskComplexGoToBoatSteeringWheel14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p4,
        "_ZN33CTaskComplexGoToBoatSteeringWheel14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s4,
        "_ZN33CTaskComplexGoToBoatSteeringWheel14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e5,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p5,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s5,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e6,
        "_ZN27CTaskComplexGoToPointAiming14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p6,
        "_ZN27CTaskComplexGoToPointAiming14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s6,
        "_ZN27CTaskComplexGoToPointAiming14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_e7,
        "_ZN34CTaskComplexGoToPointAndStandStill14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_p7,
        "_ZN34CTaskComplexGoToPointAndStandStill14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_4_s7,
        "_ZN34CTaskComplexGoToPointAndStandStill14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_5,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading14ControlSubTaskEP4CPed",
        "_ZN39CTaskComplexGoToPointAndStandStillTimed14ControlSubTaskEP4CPed",
        "_ZN29CTaskComplexGoToPointAnyMeans14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexGotoDoorAndOpen14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexInAirAndLand14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexInvestigateDeadPed14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexKillCriminal14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexKillPedFromBoat14ControlSubTaskEP4CPed"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 324; i < 332; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e0,
        "_ZN25CTaskComplexKillPedOnFoot14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[332], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p0,
        "_ZN25CTaskComplexKillPedOnFoot14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[332], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s0,
        "_ZN25CTaskComplexKillPedOnFoot14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[332], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e1,
        "_ZN30CTaskComplexKillPedOnFootArmed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p1,
        "_ZN30CTaskComplexKillPedOnFootArmed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s1,
        "_ZN30CTaskComplexKillPedOnFootArmed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e2,
        "_ZN30CTaskComplexKillPedOnFootMelee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p2,
        "_ZN30CTaskComplexKillPedOnFootMelee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s2,
        "_ZN30CTaskComplexKillPedOnFootMelee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e3,
        "_ZN32CTaskComplexKillPedOnFootStealth14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p3,
        "_ZN32CTaskComplexKillPedOnFootStealth14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s3,
        "_ZN32CTaskComplexKillPedOnFootStealth14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e4,
        "_ZN20CTaskComplexLeaveCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p4,
        "_ZN20CTaskComplexLeaveCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s4,
        "_ZN20CTaskComplexLeaveCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e5,
        "_ZN35CTaskComplexLeaveCarAsPassengerWait14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[337], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p5,
        "_ZN35CTaskComplexLeaveCarAsPassengerWait14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[337], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s5,
        "_ZN35CTaskComplexLeaveCarAsPassengerWait14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[337], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e6,
        "_ZN32CTaskComplexMedicTreatInjuredPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p6,
        "_ZN32CTaskComplexMedicTreatInjuredPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s6,
        "_ZN32CTaskComplexMedicTreatInjuredPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_e7,
        "_ZN32CTaskComplexObserveTrafficLights14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_p7,
        "_ZN32CTaskComplexObserveTrafficLights14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_6_s7,
        "_ZN32CTaskComplexObserveTrafficLights14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e0,
        "_ZN18CTaskComplexOnFire14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p0,
        "_ZN18CTaskComplexOnFire14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s0,
        "_ZN18CTaskComplexOnFire14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e1,
        "_ZN19CTaskComplexPartner14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p1,
        "_ZN19CTaskComplexPartner14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s1,
        "_ZN19CTaskComplexPartner14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e2,
        "_ZN22CTaskComplexPassObject14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p2,
        "_ZN22CTaskComplexPassObject14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s2,
        "_ZN22CTaskComplexPassObject14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e3,
        "_ZN30CTaskComplexPlayHandSignalAnim14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p3,
        "_ZN30CTaskComplexPlayHandSignalAnim14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s3,
        "_ZN30CTaskComplexPlayHandSignalAnim14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e4,
        "_ZN25CTaskComplexPolicePursuit14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[344], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p4,
        "_ZN25CTaskComplexPolicePursuit14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[344], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s4,
        "_ZN25CTaskComplexPolicePursuit14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[344], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e5,
        "_ZN29CTaskComplexProstituteSolicit14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p5,
        "_ZN29CTaskComplexProstituteSolicit14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s5,
        "_ZN29CTaskComplexProstituteSolicit14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e6,
        "_ZN25CTaskComplexReactToAttack14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p6,
        "_ZN25CTaskComplexReactToAttack14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s6,
        "_ZN25CTaskComplexReactToAttack14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_e7,
        "_ZN20CTaskComplexRoadRage14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[347], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_p7,
        "_ZN20CTaskComplexRoadRage14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[347], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_7_s7,
        "_ZN20CTaskComplexRoadRage14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[347], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e0,
        "_ZN32CTaskComplexScreamInCarThenLeave14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p0,
        "_ZN32CTaskComplexScreamInCarThenLeave14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s0,
        "_ZN32CTaskComplexScreamInCarThenLeave14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e1,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p1,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s1,
        "_ZN36CTaskComplexSeekCoverUntilTargetDead14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e2,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p2,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s2,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e3,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p3,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s3,
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e4,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p4,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s4,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e5,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[353], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p5,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[353], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s5,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[353], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e6,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p6,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s6,
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_e7,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[355], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_p7,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[355], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_8_s7,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[355], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e0,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p0,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s0,
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e1,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p1,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s1,
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e2,
        "_ZN28CTaskComplexSeekEntityAiming14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[358], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p2,
        "_ZN28CTaskComplexSeekEntityAiming14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[358], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s2,
        "_ZN28CTaskComplexSeekEntityAiming14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[358], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e3,
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[359], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p3,
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[359], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s3,
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[359], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e4,
        "_ZN24CTaskComplexShuffleSeats14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[360], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p4,
        "_ZN24CTaskComplexShuffleSeats14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[360], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s4,
        "_ZN24CTaskComplexShuffleSeats14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[360], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e5,
        "_ZN23CTaskComplexSignalAtPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p5,
        "_ZN23CTaskComplexSignalAtPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s5,
        "_ZN23CTaskComplexSignalAtPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e6,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p6,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s6,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_e7,
        "_ZN27CTaskComplexSmartFleeEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_p7,
        "_ZN27CTaskComplexSmartFleeEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_9_s7,
        "_ZN27CTaskComplexSmartFleeEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e0,
        "_ZN26CTaskComplexSmartFleePoint14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p0,
        "_ZN26CTaskComplexSmartFleePoint14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s0,
        "_ZN26CTaskComplexSmartFleePoint14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e1,
        "_ZN22CTaskComplexStareAtPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[365], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p1,
        "_ZN22CTaskComplexStareAtPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[365], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s1,
        "_ZN22CTaskComplexStareAtPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[365], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e2,
        "_ZN20CTaskComplexStealCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[366], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p2,
        "_ZN20CTaskComplexStealCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[366], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s2,
        "_ZN20CTaskComplexStealCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[366], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e3,
        "_ZN22CTaskComplexStuckInAir14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[367], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p3,
        "_ZN22CTaskComplexStuckInAir14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[367], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s3,
        "_ZN22CTaskComplexStuckInAir14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[367], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e4,
        "_ZN20CTaskComplexSunbathe14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[368], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p4,
        "_ZN20CTaskComplexSunbathe14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[368], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s4,
        "_ZN20CTaskComplexSunbathe14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[368], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e5,
        "_ZN23CTaskComplexTrackEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p5,
        "_ZN23CTaskComplexTrackEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s5,
        "_ZN23CTaskComplexTrackEntity14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e6,
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p6,
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s6,
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_e7,
        "_ZN21CTaskComplexUseEffect14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[371], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_p7,
        "_ZN21CTaskComplexUseEffect14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[371], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_10_s7,
        "_ZN21CTaskComplexUseEffect14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[371], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e0,
        "_ZN22CTaskComplexUseGoggles14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[372], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p0,
        "_ZN22CTaskComplexUseGoggles14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[372], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s0,
        "_ZN22CTaskComplexUseGoggles14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[372], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e1,
        "_ZN26CTaskComplexUseMobilePhone14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p1,
        "_ZN26CTaskComplexUseMobilePhone14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s1,
        "_ZN26CTaskComplexUseMobilePhone14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e2,
        "_ZN30CTaskComplexUsePairedAttractor14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[374], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p2,
        "_ZN30CTaskComplexUsePairedAttractor14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[374], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s2,
        "_ZN30CTaskComplexUsePairedAttractor14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[374], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e3,
        "_ZN28CTaskComplexUseScriptedBrain14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p3,
        "_ZN28CTaskComplexUseScriptedBrain14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s3,
        "_ZN28CTaskComplexUseScriptedBrain14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e4,
        "_ZN23CTaskComplexUseSwatRope14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p4,
        "_ZN23CTaskComplexUseSwatRope14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s4,
        "_ZN23CTaskComplexUseSwatRope14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e5,
        "_ZN26CTaskComplexUseWaterCannon14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p5,
        "_ZN26CTaskComplexUseWaterCannon14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s5,
        "_ZN26CTaskComplexUseWaterCannon14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e6,
        "_ZN22CTaskComplexWaitForPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[378], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p6,
        "_ZN22CTaskComplexWaitForPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[378], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s6,
        "_ZN22CTaskComplexWaitForPed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[378], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_e7,
        "_ZN28CTaskComplexWalkAlongsidePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_p7,
        "_ZN28CTaskComplexWalkAlongsidePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_11_s7,
        "_ZN28CTaskComplexWalkAlongsidePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e0,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p0,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s0,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e1,
        "_ZN24CTaskComplexWalkRoundCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p1,
        "_ZN24CTaskComplexWalkRoundCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s1,
        "_ZN24CTaskComplexWalkRoundCar14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e2,
        "_ZN25CTaskComplexWalkRoundFire14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[382], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p2,
        "_ZN25CTaskComplexWalkRoundFire14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[382], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s2,
        "_ZN25CTaskComplexWalkRoundFire14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[382], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e3,
        "_ZN27CTaskComplexWalkRoundObject14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[383], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p3,
        "_ZN27CTaskComplexWalkRoundObject14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[383], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s3,
        "_ZN27CTaskComplexWalkRoundObject14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[383], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e4,
        "_ZN18CTaskComplexWander14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[384], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p4,
        "_ZN18CTaskComplexWander14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[384], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s4,
        "_ZN18CTaskComplexWander14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[384], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e5,
        "_ZN21CTaskComplexWanderCop14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[385], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p5,
        "_ZN21CTaskComplexWanderCop14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[385], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s5,
        "_ZN21CTaskComplexWanderCop14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[385], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e6,
        "_ZN22CTaskComplexWanderFlee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[386], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p6,
        "_ZN22CTaskComplexWanderFlee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[386], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s6,
        "_ZN22CTaskComplexWanderFlee14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[386], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_e7,
        "_ZN18CTaskGangHasslePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[387], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_p7,
        "_ZN18CTaskGangHasslePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[387], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_12_s7,
        "_ZN18CTaskGangHasslePed14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[387], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_e0,
        "_ZN22CTaskGangHassleVehicle14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[388], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_p0,
        "_ZN22CTaskGangHassleVehicle14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[388], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_s0,
        "_ZN22CTaskGangHassleVehicle14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[388], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_e1,
        "_ZN23CTaskGoToVehicleAndLean14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_p1,
        "_ZN23CTaskGoToVehicleAndLean14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_s1,
        "_ZN23CTaskGoToVehicleAndLean14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_e2,
        "_ZN23CTaskInteriorShopKeeper14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[390], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_p2,
        "_ZN23CTaskInteriorShopKeeper14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[390], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_ctrl_13_s2,
        "_ZN23CTaskInteriorShopKeeper14ControlSubTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[390], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e0,
        "_ZN21CTaskComplexArrestPed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[391], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p0,
        "_ZN21CTaskComplexArrestPed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[391], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s0,
        "_ZN21CTaskComplexArrestPed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[391], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e1,
        "_ZNK20CTaskComplexCarDrive13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[392], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p1,
        "_ZNK20CTaskComplexCarDrive13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[392], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s1,
        "_ZNK20CTaskComplexCarDrive13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[392], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e2,
        "_ZN31CTaskComplexCarSlowBeDraggedOut13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[393], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p2,
        "_ZN31CTaskComplexCarSlowBeDraggedOut13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[393], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s2,
        "_ZN31CTaskComplexCarSlowBeDraggedOut13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[393], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e3,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[394], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p3,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[394], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s3,
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[394], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e4,
        "_ZNK20CTaskComplexCopInCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[395], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p4,
        "_ZNK20CTaskComplexCopInCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[395], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s4,
        "_ZNK20CTaskComplexCopInCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[395], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e5,
        "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[396], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p5,
        "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[396], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s5,
        "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[396], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e6,
        "_ZN22CTaskComplexDestroyCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[397], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p6,
        "_ZN22CTaskComplexDestroyCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[397], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s6,
        "_ZN22CTaskComplexDestroyCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[397], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_e7,
        "_ZN27CTaskComplexDestroyCarArmed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[398], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_p7,
        "_ZN27CTaskComplexDestroyCarArmed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[398], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_0_s7,
        "_ZN27CTaskComplexDestroyCarArmed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[398], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e0,
        "_ZN27CTaskComplexDestroyCarMelee13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[399], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p0,
        "_ZN27CTaskComplexDestroyCarMelee13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[399], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s0,
        "_ZN27CTaskComplexDestroyCarMelee13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[399], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e1,
        "_ZNK20CTaskComplexDieInCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[400], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p1,
        "_ZNK20CTaskComplexDieInCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[400], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s1,
        "_ZNK20CTaskComplexDieInCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[400], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e2,
        "_ZNK26CTaskComplexDriveFireTruck13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[401], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p2,
        "_ZNK26CTaskComplexDriveFireTruck13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[401], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s2,
        "_ZNK26CTaskComplexDriveFireTruck13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[401], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e3,
        "_ZNK29CTaskComplexEnterBoatAsDriver13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[402], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p3,
        "_ZNK29CTaskComplexEnterBoatAsDriver13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[402], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s3,
        "_ZNK29CTaskComplexEnterBoatAsDriver13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[402], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e4,
        "_ZN20CTaskComplexEnterCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[403], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p4,
        "_ZN20CTaskComplexEnterCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[403], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s4,
        "_ZN20CTaskComplexEnterCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[403], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e5,
        "_ZNK35CTaskComplexEnterCarAsPassengerWait13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[404], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p5,
        "_ZNK35CTaskComplexEnterCarAsPassengerWait13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[404], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s5,
        "_ZNK35CTaskComplexEnterCarAsPassengerWait13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[404], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e6,
        "_ZNK24CTaskComplexEvasiveCower13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[405], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p6,
        "_ZNK24CTaskComplexEvasiveCower13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[405], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s6,
        "_ZNK24CTaskComplexEvasiveCower13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[405], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_e7,
        "_ZNK31CTaskComplexEvasiveDiveAndGetUp13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[406], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_p7,
        "_ZNK31CTaskComplexEvasiveDiveAndGetUp13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[406], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_1_s7,
        "_ZNK31CTaskComplexEvasiveDiveAndGetUp13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[406], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_2,
        "_ZNK23CTaskComplexEvasiveStep13CreateSubTaskEi",
        "_ZN24CTaskComplexFallAndGetUp13CreateSubTaskEi",
        "_ZN27CTaskComplexFallAndStayDown13CreateSubTaskEi",
        "_ZNK24CTaskComplexFleeAnyMeans13CreateSubTaskEiP4CPed",
        "_ZN22CTaskComplexFleeEntity13CreateSubTaskEi",
        "_ZN21CTaskComplexFleePoint13CreateSubTaskEi",
        "_ZNK32CTaskComplexFollowLeaderAnyMeans13CreateSubTaskEiPK4CPed",
        "_ZN35CTaskComplexFollowLeaderInFormation13CreateSubTaskEiPK4CPed"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 407; i < 415; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e0,
        "_ZNK27CTaskComplexFollowNodeRoute13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[415], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p0,
        "_ZNK27CTaskComplexFollowNodeRoute13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[415], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s0,
        "_ZNK27CTaskComplexFollowNodeRoute13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[415], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e1,
        "_ZN29CTaskComplexFollowPatrolRoute13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[416], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p1,
        "_ZN29CTaskComplexFollowPatrolRoute13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[416], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s1,
        "_ZN29CTaskComplexFollowPatrolRoute13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[416], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e2,
        "_ZN30CTaskComplexFollowPedFootsteps13CreateSubTaskEiPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[417], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p2,
        "_ZN30CTaskComplexFollowPedFootsteps13CreateSubTaskEiPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[417], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s2,
        "_ZN30CTaskComplexFollowPedFootsteps13CreateSubTaskEiPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[417], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e3,
        "_ZN28CTaskComplexFollowPointRoute13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[418], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p3,
        "_ZN28CTaskComplexFollowPointRoute13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[418], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s3,
        "_ZN28CTaskComplexFollowPointRoute13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[418], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e4,
        "_ZN30CTaskComplexGetUpAndStandStill13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[419], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p4,
        "_ZN30CTaskComplexGetUpAndStandStill13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[419], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s4,
        "_ZN30CTaskComplexGetUpAndStandStill13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[419], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e5,
        "_ZN33CTaskComplexGoToBoatSteeringWheel13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[420], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p5,
        "_ZN33CTaskComplexGoToBoatSteeringWheel13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[420], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s5,
        "_ZN33CTaskComplexGoToBoatSteeringWheel13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[420], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e6,
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[421], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p6,
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[421], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s6,
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[421], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_e7,
        "_ZNK27CTaskComplexGoToPointAiming13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[422], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_p7,
        "_ZNK27CTaskComplexGoToPointAiming13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[422], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_3_s7,
        "_ZNK27CTaskComplexGoToPointAiming13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[422], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e0,
        "_ZNK34CTaskComplexGoToPointAndStandStill13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[423], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p0,
        "_ZNK34CTaskComplexGoToPointAndStandStill13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[423], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s0,
        "_ZNK34CTaskComplexGoToPointAndStandStill13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[423], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e1,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[424], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p1,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[424], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s1,
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[424], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e2,
        "_ZNK29CTaskComplexGoToPointAnyMeans13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[425], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p2,
        "_ZNK29CTaskComplexGoToPointAnyMeans13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[425], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s2,
        "_ZNK29CTaskComplexGoToPointAnyMeans13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[425], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e3,
        "_ZN25CTaskComplexHitPedWithCar13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[426], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p3,
        "_ZN25CTaskComplexHitPedWithCar13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[426], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s3,
        "_ZN25CTaskComplexHitPedWithCar13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[426], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e4,
        "_ZN30CTaskComplexInvestigateDeadPed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[427], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p4,
        "_ZN30CTaskComplexInvestigateDeadPed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[427], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s4,
        "_ZN30CTaskComplexInvestigateDeadPed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[427], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e5,
        "_ZN16CTaskComplexJump13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[428], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p5,
        "_ZN16CTaskComplexJump13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[428], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s5,
        "_ZN16CTaskComplexJump13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[428], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e6,
        "_ZNK24CTaskComplexKillCriminal13CreateSubTaskEiP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[429], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p6,
        "_ZNK24CTaskComplexKillCriminal13CreateSubTaskEiP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[429], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s6,
        "_ZNK24CTaskComplexKillCriminal13CreateSubTaskEiP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[429], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_e7,
        "_ZNK30CTaskComplexKillPedGroupOnFoot13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[430], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_p7,
        "_ZNK30CTaskComplexKillPedGroupOnFoot13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[430], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_4_s7,
        "_ZNK30CTaskComplexKillPedGroupOnFoot13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[430], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e0,
        "_ZN25CTaskComplexKillPedOnFoot13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[431], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p0,
        "_ZN25CTaskComplexKillPedOnFoot13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[431], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s0,
        "_ZN25CTaskComplexKillPedOnFoot13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[431], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e1,
        "_ZN30CTaskComplexKillPedOnFootArmed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[432], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p1,
        "_ZN30CTaskComplexKillPedOnFootArmed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[432], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s1,
        "_ZN30CTaskComplexKillPedOnFootArmed13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[432], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e2,
        "_ZN30CTaskComplexKillPedOnFootMelee13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[433], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p2,
        "_ZN30CTaskComplexKillPedOnFootMelee13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[433], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s2,
        "_ZN30CTaskComplexKillPedOnFootMelee13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[433], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e3,
        "_ZNK21CTaskComplexLeaveBoat13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[434], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p3,
        "_ZNK21CTaskComplexLeaveBoat13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[434], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s3,
        "_ZNK21CTaskComplexLeaveBoat13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[434], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e4,
        "_ZN20CTaskComplexLeaveCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[435], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p4,
        "_ZN20CTaskComplexLeaveCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[435], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s4,
        "_ZN20CTaskComplexLeaveCar13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[435], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e5,
        "_ZNK27CTaskComplexLeaveCarAndFlee13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[436], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p5,
        "_ZNK27CTaskComplexLeaveCarAndFlee13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[436], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s5,
        "_ZNK27CTaskComplexLeaveCarAndFlee13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[436], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e6,
        "_ZNK29CTaskComplexLeaveCarAndWander13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[437], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p6,
        "_ZNK29CTaskComplexLeaveCarAndWander13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[437], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s6,
        "_ZNK29CTaskComplexLeaveCarAndWander13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[437], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_e7,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[438], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_p7,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[438], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_5_s7,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[438], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e0,
        "_ZN32CTaskComplexMedicTreatInjuredPed13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[439], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p0,
        "_ZN32CTaskComplexMedicTreatInjuredPed13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[439], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s0,
        "_ZN32CTaskComplexMedicTreatInjuredPed13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[439], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e1,
        "_ZNK27CTaskComplexMoveBackAndJump13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[440], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p1,
        "_ZNK27CTaskComplexMoveBackAndJump13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[440], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s1,
        "_ZNK27CTaskComplexMoveBackAndJump13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[440], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e2,
        "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[441], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p2,
        "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[441], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s2,
        "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[441], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e3,
        "_ZNK18CTaskComplexOnFire13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[442], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p3,
        "_ZNK18CTaskComplexOnFire13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[442], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s3,
        "_ZNK18CTaskComplexOnFire13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[442], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e4,
        "_ZN30CTaskComplexPlayHandSignalAnim13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[443], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p4,
        "_ZN30CTaskComplexPlayHandSignalAnim13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[443], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s4,
        "_ZN30CTaskComplexPlayHandSignalAnim13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[443], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e5,
        "_ZNK25CTaskComplexPolicePursuit13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[444], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p5,
        "_ZNK25CTaskComplexPolicePursuit13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[444], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s5,
        "_ZNK25CTaskComplexPolicePursuit13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[444], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e6,
        "_ZNK26CTaskComplexPresentIDToCop13CreateSubTaskEiPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[445], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p6,
        "_ZNK26CTaskComplexPresentIDToCop13CreateSubTaskEiPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[445], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s6,
        "_ZNK26CTaskComplexPresentIDToCop13CreateSubTaskEiPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[445], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_e7,
        "_ZN29CTaskComplexProstituteSolicit13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[446], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_p7,
        "_ZN29CTaskComplexProstituteSolicit13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[446], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_6_s7,
        "_ZN29CTaskComplexProstituteSolicit13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[446], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e0,
        "_ZN25CTaskComplexReactToAttack13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[447], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p0,
        "_ZN25CTaskComplexReactToAttack13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[447], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s0,
        "_ZN25CTaskComplexReactToAttack13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[447], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e1,
        "_ZN29CTaskComplexReactToGunAimedAt13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[448], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p1,
        "_ZN29CTaskComplexReactToGunAimedAt13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[448], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s1,
        "_ZN29CTaskComplexReactToGunAimedAt13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[448], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e2,
        "_ZNK20CTaskComplexRoadRage13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[449], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p2,
        "_ZNK20CTaskComplexRoadRage13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[449], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s2,
        "_ZNK20CTaskComplexRoadRage13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[449], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e3,
        "_ZN32CTaskComplexScreamInCarThenLeave13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[450], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p3,
        "_ZN32CTaskComplexScreamInCarThenLeave13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[450], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s3,
        "_ZN32CTaskComplexScreamInCarThenLeave13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[450], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e4,
        "_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[451], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p4,
        "_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[451], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s4,
        "_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[451], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e5,
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[452], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p5,
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[452], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s5,
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[452], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e6,
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[453], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p6,
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[453], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s6,
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[453], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_e7,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[454], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_p7,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[454], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_7_s7,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[454], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e0,
        "_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[455], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p0,
        "_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[455], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s0,
        "_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[455], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e1,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[456], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p1,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[456], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s1,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[456], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e2,
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[457], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p2,
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[457], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s2,
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[457], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e3,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[458], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p3,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[458], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s3,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[458], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e4,
        "_ZN24CTaskComplexShuffleSeats13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[459], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p4,
        "_ZN24CTaskComplexShuffleSeats13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[459], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s4,
        "_ZN24CTaskComplexShuffleSeats13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[459], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e5,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[460], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p5,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[460], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s5,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[460], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e6,
        "_ZN27CTaskComplexSmartFleeEntity13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[461], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p6,
        "_ZN27CTaskComplexSmartFleeEntity13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[461], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s6,
        "_ZN27CTaskComplexSmartFleeEntity13CreateSubTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[461], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_e7,
        "_ZN26CTaskComplexSmartFleePoint13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[462], g, 0);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_p7,
        "_ZN26CTaskComplexSmartFleePoint13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[462], g, 1);
}

DT_TEST(tasks_wave9, tasks_w9_create_8_s7,
        "_ZN26CTaskComplexSmartFleePoint13CreateSubTaskEiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[462], g, 2);
}

DT_TEST(tasks_wave9, tasks_w9_create_9,
        "_ZN20CTaskComplexStealCar13CreateSubTaskEiP4CPed",
        "_ZN22CTaskComplexStuckInAir13CreateSubTaskEiP4CPed",
        "_ZN20CTaskComplexSunbathe13CreateSubTaskEiP4CPed",
        "_ZN25CTaskComplexTreatAccident13CreateSubTaskEiPK4CPed",
        "_ZN30CTaskComplexUsePairedAttractor13CreateSubTaskEiP4CPed",
        "_ZNK23CTaskComplexUseSwatRope13CreateSubTaskEiP4CPed",
        "_ZN25CTaskComplexWaitForBackup13CreateSubTaskEiP4CPed",
        "_ZNK28CTaskComplexWalkAlongsidePed13CreateSubTaskEiP4CPed"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 463; i < 471; ++i) runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave9, tasks_w9_create_10,
        "_ZNK36CTaskComplexWalkRoundBuildingAttempt13CreateSubTaskEiP4CPed",
        "_ZNK27CTaskComplexWalkRoundObject13CreateSubTaskEiPK4CPed",
        "_ZN18CTaskComplexWander13CreateSubTaskEPK4CPedi"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 471; i < 474; ++i) runEntry(c, kEntries[i], g);
}
