// Differential A/B wave 10: Tasks ped-driven methods
// (ProcessPed / MakeAbortable / StartAnim / SetPedPosition /
// ped-arg helpers).
//
// Why this group: at HEAD f511b8f (verified 7,903/18,265) the
// ledger has 9,612 symbols with no DT_TEST coverage.
// RenderWare (1,713) and Library/CRT
// (1,478) are larger but, as waves 8/9
// documented, have no coherent isolated 300+ slice
// (TU-statics, emu/RQ GL state, libpng/OpenAL/OSWrapper
// splits). Tasks (730) is next and still has
// one coherent family left after waves 6 (dtors), 7 (ctors),
// 8 (Clone/Serialize/CreateTask) and 9 (subtask lifecycle):
// every uncovered Tasks method whose signature is
// (CPed*) / (CPed const*) / (CPed*, int, CEvent const*) --
// 388 symbols (ProcessPed 99, MakeAbortable 69, StartAnim 39,
// SetPedPosition 19, ScanForStuff 9, IK helpers, route/cover
// helpers, ...), 170 classes. This file calls all 388; no
// exclusions. Remaining Tasks signatures (no-arg, group,
// vehicle-ref, anim-callback, ...) are a later wave.
//
// Strategy: wave 9 fixture generalised unchanged in spirit --
// per-side fake pools in every CPools global (task/allocator/
// route dedicated; ped/vehicle/building/object/dummy/
// colmodel/event/intelligence/attractor/node pools share one
// storage whose slot 0 is the fake entity), CReferences
// pEmptyList, CWorld::Players[0] = fake ped (FindPlayerPed),
// seeded CTimer/save work buffer, rand() reseeded per side.
// Self object: small-int pattern ([1,0,0,0]/[2,0,0,0] lanes,
// float fields denormal-tiny -- stated scope limit) with
// entity pointer lanes, real class vtable planted per side
// (self virtuals run real bodies; recording fake vtable only
// if the vtable symbol does not resolve), m_pParent and
// m_pSubTask = recording fake subtask (GetTaskType cycles
// 203/704/903/1302, MakeAbortable/IsSimpleTask vary by
// iteration, call counts compared). Self buffer is 0x1000
// (task fields live in the first 0xA8 pool stride) so a
// static member that reads its first argument as a ped still
// reads inside fixture storage. Fake ped/entity/intelligence/
// aux/matrix as wave 9 (curated zeroed state, health 100,
// unarmed, in-vehicle byte and ped type varied). MakeAbortable
// additionally gets priority cycling 1/0/2/1 and a fake
// CEvent (generic vtable, small-int pattern, entity lanes).
// Return value is classified (null/bool/small int vs pool
// slot / subtask / self / ped / entity offset / other);
// self, subtask, ped, entity, intelligence, aux, matrix,
// event, all pool storage/flags/freeIndex and reference
// nodes are compared with pointer lanes normalised.
// Cases split to <=8 symbols so one crash blocks <=8.
//
// Honest scope: null-ped / null-subtask / null-event branches
// are not exercised (several bodies dereference without a
// null check, quirk kept); float fields of self/subtask/event
// are zero or denormal-tiny; ped/entity state beyond the
// seeded offsets is zero, so anim/speech/weapon/streaming
// helpers run their empty-state gates, not live anim/audio/
// model state (StartAnim bodies in particular mostly bail on
// the zeroed association state); a float/CVector return
// (s0 / sret) is not captured directly -- only the integer
// return lane and side effects are compared, and an sret
// callee sees the fixture buffers shifted by one argument,
// identically on both sides; globals defined only in the
// original (extern asm names) are shared between sides, so a
// body mutating one can make the second side see mutated
// state -- recorded as a failure for triage, not hidden.
//
// Triage round (r10: 43/49 cases crash, only 44/388 symbols
// verified -- one crasher per 8-symbol case blocked the rest):
//  - Cases split per entry, three lane variants each (wave 8
//    precedent; passing any variant verifies the symbol):
//    e = entity lanes as before; s = scalar/null self lanes
//    (vtable/parent/subtask still planted, event lanes null)
//    for bodies that null-check m_pAnim/m_pTarget/m_pAccident
//    and bail, instead of dereferencing the fake entity as
//    an anim association/accident/subtask; p = ped lanes for
//    bodies that dereference a target-ped field (health,
//    intelligence, vehicle, IsAlive virtual).
//  - Fixture hardening (wave 8 triage pattern, missing here):
//    CAnimManager::ms_aAnimAssocGroups seeded zeroed per side
//    and CModelInfo::ms_modelInfoPtrs[0..4096) pointed at the
//    fake entity (anim/model lookups in ProcessPed/StartAnim
//    were null in the unbooted libs); ped/entity m_pRwObject
//    (+0x20) pointed at a zeroed clump buffer so
//    RpAnimBlendClumpGetFirstAssociation sees an
//    uninitialised clump (null association) instead of
//    dereferencing a null clump.
//  - Heap-lane normalisation: one-sided-near (heap chunk
//    within 128 MB of one library only) is heap, not a
//    vtable/function lane (those are near both); wave 8
//    CreateTask accident-lane fail was this shape.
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
    alignas(1024) unsigned char objBuf[0x1000]; // task fields in first 0xA8; tail guards static-as-ped reads
    alignas(1024) unsigned char eventBuf[0x400];
    alignas(1024) unsigned char subBuf[0xA8];
    alignas(1024) unsigned char intelBuf[0x400];
    alignas(1024) unsigned char auxBuf[0x1000];
    alignas(1024) unsigned char matBuf[0x80];
    alignas(1024) unsigned char clumpBuf[0x400];
    alignas(16) unsigned char assocGroups[256 * 0x20];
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
    void** assocO = nullptr; void** assocR = nullptr;
    void* assocSavedO = nullptr; void* assocSavedR = nullptr;
    static constexpr int kModelInfos = 4096;
    void** modelO = nullptr; void** modelR = nullptr;
    void* modelSavedO[kModelInfos];
    void* modelSavedR[kModelInfos];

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
        ok = resolve(c, "_ZN12CAnimManager19ms_aAnimAssocGroupsE",
                     assocO, assocR, false) && ok;
        ok = resolve(c, "_ZN10CModelInfo16ms_modelInfoPtrsE",
                     modelO, modelR, false) && ok;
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
        if (assocO) assocSavedO = *assocO;
        if (assocR) assocSavedR = *assocR;
        if (modelO) std::memcpy(modelSavedO, modelO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelSavedR, modelR, sizeof modelSavedR);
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
        std::memset(s.clumpBuf, 0, sizeof s.clumpBuf);
        std::memset(s.assocGroups, 0, sizeof s.assocGroups);
        put<void*>(s.entBuf, 0x20, s.clumpBuf); // m_pRwObject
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
        put<void*>(s.pedBuf, 0x20, s.clumpBuf); // m_pRwObject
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
            const size_t n = buf == s.objBuf ? sizeof s.objBuf : 0xA8;
            if (iter == 0 || iter == 3) {
                std::memset(buf, 0, n);
            } else {
                const unsigned char v = iter == 1 ? 1 : 2;
                for (size_t i = 0; i < n; ++i)
                    buf[i] = (i % 4 == 0) ? v : 0;
            }
            for (size_t off = 0; off < n; off += 8)
                put<void*>(buf, off, s.entBuf);
        }
        put<void*>(s.subBuf, 0, g_fakeVtable);
        put<void*>(s.subBuf, 0x10, s.subBuf); // GetSubTask chain
        put<int>(s.subBuf, 0x18, kSubType[iter]);
        put<int>(s.subBuf, 0x1C, iter & 1);   // IsSimpleTask
        put<void*>(s.subBuf, 0x20, s.subBuf); // Clone/Create* return
        put<int>(s.subBuf, 0x28, iter == 1 ? 0 : 1); // MakeAbortable
        // Fake CEvent for MakeAbortable: generic vtable, small-int
        // pattern, entity lanes (event type/id fields stay small).
        {
            const unsigned char v = static_cast<unsigned char>(iter);
            for (size_t i = 0; i < sizeof s.eventBuf; ++i)
                s.eventBuf[i] = (i % 4 == 0) ? v : 0;
            for (size_t off = 8; off < sizeof s.eventBuf; off += 8)
                put<void*>(s.eventBuf, off, s.entBuf);
            put<void*>(s.eventBuf, 0, g_genericVtable);
            put<int>(s.eventBuf, 0x08, 1 + iter); // event type-ish
        }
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
        if (assocO) *assocO = o.assocGroups;
        if (assocR) *assocR = r.assocGroups;
        if (modelO)
            for (int i = 0; i < kModelInfos; ++i) modelO[i] = o.entBuf;
        if (modelR)
            for (int i = 0; i < kModelInfos; ++i) modelR[i] = r.entBuf;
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
        if (assocO) *assocO = assocSavedO;
        if (assocR) *assocR = assocSavedR;
        if (modelO) std::memcpy(modelO, modelSavedO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelR, modelSavedR, sizeof modelSavedR);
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
    long ev = rel(v, s.eventBuf, sizeof s.eventBuf);
    if (ev >= 0) return 0x6000 + ev;
    long cl = rel(v, s.clumpBuf, sizeof s.clumpBuf);
    if (cl >= 0) return 0x7000 + cl;
    long as = rel(v, s.assocGroups, sizeof s.assocGroups);
    if (as >= 0) return 0x8000 + as;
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
        tryBuf(g.o.eventBuf, g.r.eventBuf, sizeof g.o.eventBuf, 0x90000);
        tryBuf(g.o.clumpBuf, g.r.clumpBuf, sizeof g.o.clumpBuf, 0xA0000);
        tryBuf(g.o.assocGroups, g.r.assocGroups,
               sizeof g.o.assocGroups, 0xB0000);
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
        } else if (!(nearO && nearR) && pa < 0 && pb < 0) {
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
    expectNorm(c, g.o.eventBuf, g.r.eventBuf, sizeof g.o.eventBuf, g,
               fnO, fnR, -1, what);
    expectNorm(c, g.o.clumpBuf, g.r.clumpBuf, sizeof g.o.clumpBuf, g,
               fnO, fnR, -1, what);
    expectNorm(c, g.o.assocGroups, g.r.assocGroups,
               sizeof g.o.assocGroups, g, fnO, fnR, -1, what);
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

// kind: 0 f(self, CPed*), 1 f(self, CPed*, int, CEvent const*)
struct Entry { const char* sym; const char* vtable; int kind; };

// laneMode: 0 entity lanes (e), 1 scalar/null lanes (s),
// 2 ped lanes (p); see header triage note.
void runEntry(dt::Ctx& c, const Entry& e, Guards& g, int laneMode = 0) {
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    void* ovt = c.origFn(e.vtable);
    void* rvt = c.revFn(e.vtable);
    static const int kAbortPrio[4] = {1, 0, 2, 1};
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
            if (laneMode != 0) {
                void* lane = laneMode == 1
                                 ? nullptr
                                 : static_cast<void*>(s.pedBuf);
                for (size_t off = 0x18; off < 0xA8; off += 8)
                    put<void*>(s.objBuf, off, lane);
                if (laneMode == 1)
                    for (size_t off = 0x10; off < sizeof s.eventBuf;
                         off += 8)
                        put<void*>(s.eventBuf, off, nullptr);
            }
            put<void*>(s.objBuf, 0x08, s.subBuf); // m_pParent
            put<void*>(s.objBuf, 0x10, s.subBuf); // m_pSubTask
            put<void*>(s.subBuf, 0x08, s.objBuf);
            g_rec.reset();
            void* fn = origSide ? fnO : fnR;
            void* ret = nullptr;
            if (e.kind == 0) {
                ret = reinterpret_cast<void* (*)(void*, void*)>(fn)(
                    s.objBuf, s.pedBuf);
            } else {
                ret = reinterpret_cast<void* (*)(void*, void*, int,
                                                  const void*)>(fn)(
                    s.objBuf, s.pedBuf, kAbortPrio[iter], s.eventBuf);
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
    {"_ZN21CTaskInteriorLieInBed10ProcessPedEP4CPed", "_ZTV21CTaskInteriorLieInBed", 0}, // CTaskInteriorLieInBed::ProcessPed(CPed*)
    {"_ZN22CTaskInteriorSitAtDesk10ProcessPedEP4CPed", "_ZTV22CTaskInteriorSitAtDesk", 0}, // CTaskInteriorSitAtDesk::ProcessPed(CPed*)
    {"_ZN23CTaskInteriorSitInChair10ProcessPedEP4CPed", "_ZTV23CTaskInteriorSitInChair", 0}, // CTaskInteriorSitInChair::ProcessPed(CPed*)
    {"_ZN18CTaskLeanOnVehicle10ProcessPedEP4CPed", "_ZTV18CTaskLeanOnVehicle", 0}, // CTaskLeanOnVehicle::ProcessPed(CPed*)
    {"_ZN25CTaskSimpleAchieveHeading10ProcessPedEP4CPed", "_ZTV25CTaskSimpleAchieveHeading", 0}, // CTaskSimpleAchieveHeading::ProcessPed(CPed*)
    {"_ZN35CTaskSimpleAffectSecondaryBehaviour10ProcessPedEP4CPed", "_ZTV35CTaskSimpleAffectSecondaryBehaviour", 0}, // CTaskSimpleAffectSecondaryBehaviour::ProcessPed(CPed*)
    {"_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed", "_ZTV20CTaskSimpleArrestPed", 0}, // CTaskSimpleArrestPed::ProcessPed(CPed*)
    {"_ZN16CTaskSimpleBeHit10ProcessPedEP4CPed", "_ZTV16CTaskSimpleBeHit", 0}, // CTaskSimpleBeHit::ProcessPed(CPed*)
    {"_ZN27CTaskSimpleBeHitWhileMoving10ProcessPedEP4CPed", "_ZTV27CTaskSimpleBeHitWhileMoving", 0}, // CTaskSimpleBeHitWhileMoving::ProcessPed(CPed*)
    {"_ZN27CTaskSimpleBeKickedOnGround10ProcessPedEP4CPed", "_ZTV27CTaskSimpleBeKickedOnGround", 0}, // CTaskSimpleBeKickedOnGround::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleBikeJacked10ProcessPedEP4CPed", "_ZTV21CTaskSimpleBikeJacked", 0}, // CTaskSimpleBikeJacked::ProcessPed(CPed*)
    {"_ZN19CTaskSimpleCarAlign10ProcessPedEP4CPed", "_ZTV19CTaskSimpleCarAlign", 0}, // CTaskSimpleCarAlign::ProcessPed(CPed*)
    {"_ZN33CTaskSimpleCarCloseDoorFromInside10ProcessPedEP4CPed", "_ZTV33CTaskSimpleCarCloseDoorFromInside", 0}, // CTaskSimpleCarCloseDoorFromInside::ProcessPed(CPed*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutside10ProcessPedEP4CPed", "_ZTV34CTaskSimpleCarCloseDoorFromOutside", 0}, // CTaskSimpleCarCloseDoorFromOutside::ProcessPed(CPed*)
    {"_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed", "_ZTV19CTaskSimpleCarDrive", 0}, // CTaskSimpleCarDrive::ProcessPed(CPed*)
    {"_ZN24CTaskSimpleCarDriveTimed10ProcessPedEP4CPed", "_ZTV24CTaskSimpleCarDriveTimed", 0}, // CTaskSimpleCarDriveTimed::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleCarFallOut10ProcessPedEP4CPed", "_ZTV21CTaskSimpleCarFallOut", 0}, // CTaskSimpleCarFallOut::ProcessPed(CPed*)
    {"_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed", "_ZTV25CTaskSimpleCarForcePedOut", 0}, // CTaskSimpleCarForcePedOut::ProcessPed(CPed*)
    {"_ZN19CTaskSimpleCarGetIn10ProcessPedEP4CPed", "_ZTV19CTaskSimpleCarGetIn", 0}, // CTaskSimpleCarGetIn::ProcessPed(CPed*)
    {"_ZN20CTaskSimpleCarGetOut10ProcessPedEP4CPed", "_ZTV20CTaskSimpleCarGetOut", 0}, // CTaskSimpleCarGetOut::ProcessPed(CPed*)
    {"_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed", "_ZTV48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse", 0}, // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleCarJumpOut10ProcessPedEP4CPed", "_ZTV21CTaskSimpleCarJumpOut", 0}, // CTaskSimpleCarJumpOut::ProcessPed(CPed*)
    {"_ZN33CTaskSimpleCarOpenDoorFromOutside10ProcessPedEP4CPed", "_ZTV33CTaskSimpleCarOpenDoorFromOutside", 0}, // CTaskSimpleCarOpenDoorFromOutside::ProcessPed(CPed*)
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutside10ProcessPedEP4CPed", "_ZTV39CTaskSimpleCarOpenLockedDoorFromOutside", 0}, // CTaskSimpleCarOpenLockedDoorFromOutside::ProcessPed(CPed*)
    {"_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed", "_ZTV30CTaskSimpleCarSetPedInAsDriver", 0}, // CTaskSimpleCarSetPedInAsDriver::ProcessPed(CPed*)
    {"_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed", "_ZTV33CTaskSimpleCarSetPedInAsPassenger", 0}, // CTaskSimpleCarSetPedInAsPassenger::ProcessPed(CPed*)
    {"_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed", "_ZTV23CTaskSimpleCarSetPedOut", 0}, // CTaskSimpleCarSetPedOut::ProcessPed(CPed*)
    {"_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed", "_ZTV34CTaskSimpleCarSetPedSlowDraggedOut", 0}, // CTaskSimpleCarSetPedSlowDraggedOut::ProcessPed(CPed*)
    {"_ZN27CTaskSimpleCarSetTempAction10ProcessPedEP4CPed", "_ZTV27CTaskSimpleCarSetTempAction", 0}, // CTaskSimpleCarSetTempAction::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleCarShuffle10ProcessPedEP4CPed", "_ZTV21CTaskSimpleCarShuffle", 0}, // CTaskSimpleCarShuffle::ProcessPed(CPed*)
    {"_ZN30CTaskSimpleCarSlowBeDraggedOut10ProcessPedEP4CPed", "_ZTV30CTaskSimpleCarSlowBeDraggedOut", 0}, // CTaskSimpleCarSlowBeDraggedOut::ProcessPed(CPed*)
    {"_ZN28CTaskSimpleCarSlowDragPedOut10ProcessPedEP4CPed", "_ZTV28CTaskSimpleCarSlowDragPedOut", 0}, // CTaskSimpleCarSlowDragPedOut::ProcessPed(CPed*)
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse10ProcessPedEP4CPed", "_ZTV37CTaskSimpleCarWaitForDoorNotToBeInUse", 0}, // CTaskSimpleCarWaitForDoorNotToBeInUse::ProcessPed(CPed*)
    {"_ZN28CTaskSimpleCarWaitToSlowDown10ProcessPedEP4CPed", "_ZTV28CTaskSimpleCarWaitToSlowDown", 0}, // CTaskSimpleCarWaitToSlowDown::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleChoking10ProcessPedEP4CPed", "_ZTV18CTaskSimpleChoking", 0}, // CTaskSimpleChoking::ProcessPed(CPed*)
    {"_ZN22CTaskSimpleClearLookAt10ProcessPedEP4CPed", "_ZTV22CTaskSimpleClearLookAt", 0}, // CTaskSimpleClearLookAt::ProcessPed(CPed*)
    {"_ZN16CTaskSimpleClimb10ProcessPedEP4CPed", "_ZTV16CTaskSimpleClimb", 0}, // CTaskSimpleClimb::ProcessPed(CPed*)
    {"_ZN28CTaskSimpleCreateCarAndGetIn10ProcessPedEP4CPed", "_ZTV28CTaskSimpleCreateCarAndGetIn", 0}, // CTaskSimpleCreateCarAndGetIn::ProcessPed(CPed*)
    {"_ZN15CTaskSimpleDead10ProcessPedEP4CPed", "_ZTV15CTaskSimpleDead", 0}, // CTaskSimpleDead::ProcessPed(CPed*)
    {"_ZN14CTaskSimpleDie10ProcessPedEP4CPed", "_ZTV14CTaskSimpleDie", 0}, // CTaskSimpleDie::ProcessPed(CPed*)
    {"_ZN19CTaskSimpleDieInCar10ProcessPedEP4CPed", "_ZTV19CTaskSimpleDieInCar", 0}, // CTaskSimpleDieInCar::ProcessPed(CPed*)
    {"_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed", "_ZTV23CTaskSimpleDoHandSignal", 0}, // CTaskSimpleDoHandSignal::ProcessPed(CPed*)
    {"_ZN16CTaskSimpleDrown10ProcessPedEP4CPed", "_ZTV16CTaskSimpleDrown", 0}, // CTaskSimpleDrown::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleDrownInCar10ProcessPedEP4CPed", "_ZTV21CTaskSimpleDrownInCar", 0}, // CTaskSimpleDrownInCar::ProcessPed(CPed*)
    {"_ZN15CTaskSimpleDuck10ProcessPedEP4CPed", "_ZTV15CTaskSimpleDuck", 0}, // CTaskSimpleDuck::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleDuckToggle10ProcessPedEP4CPed", "_ZTV21CTaskSimpleDuckToggle", 0}, // CTaskSimpleDuckToggle::ProcessPed(CPed*)
    {"_ZN33CTaskSimpleDuckWhileShotsWhizzing10ProcessPedEP4CPed", "_ZTV33CTaskSimpleDuckWhileShotsWhizzing", 0}, // CTaskSimpleDuckWhileShotsWhizzing::ProcessPed(CPed*)
    {"_ZN22CTaskSimpleEvasiveDive10ProcessPedEP4CPed", "_ZTV22CTaskSimpleEvasiveDive", 0}, // CTaskSimpleEvasiveDive::ProcessPed(CPed*)
    {"_ZN22CTaskSimpleEvasiveStep10ProcessPedEP4CPed", "_ZTV22CTaskSimpleEvasiveStep", 0}, // CTaskSimpleEvasiveStep::ProcessPed(CPed*)
    {"_ZN17CTaskSimpleFacial10ProcessPedEP4CPed", "_ZTV17CTaskSimpleFacial", 0}, // CTaskSimpleFacial::ProcessPed(CPed*)
    {"_ZN15CTaskSimpleFall10ProcessPedEP4CPed", "_ZTV15CTaskSimpleFall", 0}, // CTaskSimpleFall::ProcessPed(CPed*)
    {"_ZN16CTaskSimpleFight10ProcessPedEP4CPed", "_ZTV16CTaskSimpleFight", 0}, // CTaskSimpleFight::ProcessPed(CPed*)
    {"_ZN26CTaskSimpleFightingControl10ProcessPedEP4CPed", "_ZTV26CTaskSimpleFightingControl", 0}, // CTaskSimpleFightingControl::ProcessPed(CPed*)
    {"_ZN22CTaskSimpleGangDriveBy10ProcessPedEP4CPed", "_ZTV22CTaskSimpleGangDriveBy", 0}, // CTaskSimpleGangDriveBy::ProcessPed(CPed*)
    {"_ZN16CTaskSimpleGetUp10ProcessPedEP4CPed", "_ZTV16CTaskSimpleGetUp", 0}, // CTaskSimpleGetUp::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleGiveCPR10ProcessPedEP4CPed", "_ZTV18CTaskSimpleGiveCPR", 0}, // CTaskSimpleGiveCPR::ProcessPed(CPed*)
    {"_ZN20CTaskSimpleGoToPoint10ProcessPedEP4CPed", "_ZTV20CTaskSimpleGoToPoint", 0}, // CTaskSimpleGoToPoint::ProcessPed(CPed*)
    {"_ZN24CTaskSimpleGoToPointFine10ProcessPedEP4CPed", "_ZTV24CTaskSimpleGoToPointFine", 0}, // CTaskSimpleGoToPointFine::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleGunControl10ProcessPedEP4CPed", "_ZTV21CTaskSimpleGunControl", 0}, // CTaskSimpleGunControl::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleHitHead10ProcessPedEP4CPed", "_ZTV18CTaskSimpleHitHead", 0}, // CTaskSimpleHitHead::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleHoldEntity10ProcessPedEP4CPed", "_ZTV21CTaskSimpleHoldEntity", 0}, // CTaskSimpleHoldEntity::ProcessPed(CPed*)
    {"_ZN25CTaskSimpleHurtPedWithCar10ProcessPedEP4CPed", "_ZTV25CTaskSimpleHurtPedWithCar", 0}, // CTaskSimpleHurtPedWithCar::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleIKChain10ProcessPedEP4CPed", "_ZTV18CTaskSimpleIKChain", 0}, // CTaskSimpleIKChain::ProcessPed(CPed*)
    {"_ZN20CTaskSimpleIKManager10ProcessPedEP4CPed", "_ZTV20CTaskSimpleIKManager", 0}, // CTaskSimpleIKManager::ProcessPed(CPed*)
    {"_ZN16CTaskSimpleInAir10ProcessPedEP4CPed", "_ZTV16CTaskSimpleInAir", 0}, // CTaskSimpleInAir::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleJetPack10ProcessPedEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::ProcessPed(CPed*)
    {"_ZN15CTaskSimpleJump10ProcessPedEP4CPed", "_ZTV15CTaskSimpleJump", 0}, // CTaskSimpleJump::ProcessPed(CPed*)
    {"_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed", "_ZTV25CTaskSimpleKillPedWithCar", 0}, // CTaskSimpleKillPedWithCar::ProcessPed(CPed*)
    {"_ZN15CTaskSimpleLand10ProcessPedEP4CPed", "_ZTV15CTaskSimpleLand", 0}, // CTaskSimpleLand::ProcessPed(CPed*)
    {"_ZN22CTaskSimpleOnEscalator10ProcessPedEP4CPed", "_ZTV22CTaskSimpleOnEscalator", 0}, // CTaskSimpleOnEscalator::ProcessPed(CPed*)
    {"_ZN21CTaskSimplePickUpBike10ProcessPedEP4CPed", "_ZTV21CTaskSimplePickUpBike", 0}, // CTaskSimplePickUpBike::ProcessPed(CPed*)
    {"_ZN29CTaskSimplePlayHandSignalAnim10ProcessPedEP4CPed", "_ZTV29CTaskSimplePlayHandSignalAnim", 0}, // CTaskSimplePlayHandSignalAnim::ProcessPed(CPed*)
    {"_ZN23CTaskSimplePlayerOnFire10ProcessPedEP4CPed", "_ZTV23CTaskSimplePlayerOnFire", 0}, // CTaskSimplePlayerOnFire::ProcessPed(CPed*)
    {"_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed", "_ZTV23CTaskSimplePlayerOnFoot", 0}, // CTaskSimplePlayerOnFoot::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleRunAnim10ProcessPedEP4CPed", "_ZTV18CTaskSimpleRunAnim", 0}, // CTaskSimpleRunAnim::ProcessPed(CPed*)
    {"_ZN30CTaskSimpleRunAnimLoopedMiddle10ProcessPedEP4CPed", "_ZTV30CTaskSimpleRunAnimLoopedMiddle", 0}, // CTaskSimpleRunAnimLoopedMiddle::ProcessPed(CPed*)
    {"_ZN23CTaskSimpleRunNamedAnim10ProcessPedEP4CPed", "_ZTV23CTaskSimpleRunNamedAnim", 0}, // CTaskSimpleRunNamedAnim::ProcessPed(CPed*)
    {"_ZN23CTaskSimpleRunTimedAnim10ProcessPedEP4CPed", "_ZTV23CTaskSimpleRunTimedAnim", 0}, // CTaskSimpleRunTimedAnim::ProcessPed(CPed*)
    {"_ZN14CTaskSimpleSay10ProcessPedEP4CPed", "_ZTV14CTaskSimpleSay", 0}, // CTaskSimpleSay::ProcessPed(CPed*)
    {"_ZN31CTaskSimpleSetCharDecisionMaker10ProcessPedEP4CPed", "_ZTV31CTaskSimpleSetCharDecisionMaker", 0}, // CTaskSimpleSetCharDecisionMaker::ProcessPed(CPed*)
    {"_ZN29CTaskSimpleSetPedAsAutoDriver10ProcessPedEP4CPed", "_ZTV29CTaskSimpleSetPedAsAutoDriver", 0}, // CTaskSimpleSetPedAsAutoDriver::ProcessPed(CPed*)
    {"_ZN20CTaskSimpleShakeFist10ProcessPedEP4CPed", "_ZTV20CTaskSimpleShakeFist", 0}, // CTaskSimpleShakeFist::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleSitDown10ProcessPedEP4CPed", "_ZTV18CTaskSimpleSitDown", 0}, // CTaskSimpleSitDown::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleSitIdle10ProcessPedEP4CPed", "_ZTV18CTaskSimpleSitIdle", 0}, // CTaskSimpleSitIdle::ProcessPed(CPed*)
    {"_ZN23CTaskSimpleSlideToCoord10ProcessPedEP4CPed", "_ZTV23CTaskSimpleSlideToCoord", 0}, // CTaskSimpleSlideToCoord::ProcessPed(CPed*)
    {"_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed", "_ZTV21CTaskSimpleStandStill", 0}, // CTaskSimpleStandStill::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleStandUp10ProcessPedEP4CPed", "_ZTV18CTaskSimpleStandUp", 0}, // CTaskSimpleStandUp::ProcessPed(CPed*)
    {"_ZN22CTaskSimpleStealthKill10ProcessPedEP4CPed", "_ZTV22CTaskSimpleStealthKill", 0}, // CTaskSimpleStealthKill::ProcessPed(CPed*)
    {"_ZN15CTaskSimpleSwim10ProcessPedEP4CPed", "_ZTV15CTaskSimpleSwim", 0}, // CTaskSimpleSwim::ProcessPed(CPed*)
    {"_ZN23CTaskSimpleThrowControl10ProcessPedEP4CPed", "_ZTV23CTaskSimpleThrowControl", 0}, // CTaskSimpleThrowControl::ProcessPed(CPed*)
    {"_ZN26CTaskSimpleThrowProjectile10ProcessPedEP4CPed", "_ZTV26CTaskSimpleThrowProjectile", 0}, // CTaskSimpleThrowProjectile::ProcessPed(CPed*)
    {"_ZN16CTaskSimpleTired10ProcessPedEP4CPed", "_ZTV16CTaskSimpleTired", 0}, // CTaskSimpleTired::ProcessPed(CPed*)
    {"_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed", "_ZTV23CTaskSimpleTriggerEvent", 0}, // CTaskSimpleTriggerEvent::ProcessPed(CPed*)
    {"_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed", "_ZTV24CTaskSimpleTriggerLookAt", 0}, // CTaskSimpleTriggerLookAt::ProcessPed(CPed*)
    {"_ZN18CTaskSimpleTurn18010ProcessPedEP4CPed", "_ZTV18CTaskSimpleTurn180", 0}, // CTaskSimpleTurn180::ProcessPed(CPed*)
    {"_ZN17CTaskSimpleUseGun10ProcessPedEP4CPed", "_ZTV17CTaskSimpleUseGun", 0}, // CTaskSimpleUseGun::ProcessPed(CPed*)
    {"_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10ProcessPedEP4CPed", "_ZTV40CTaskSimpleWaitUntilLeaderAreaCodesMatch", 0}, // CTaskSimpleWaitUntilLeaderAreaCodesMatch::ProcessPed(CPed*)
    {"_ZN30CTaskSimpleWaitUntilPedIsInCar10ProcessPedEP4CPed", "_ZTV30CTaskSimpleWaitUntilPedIsInCar", 0}, // CTaskSimpleWaitUntilPedIsInCar::ProcessPed(CPed*)
    {"_ZN31CTaskSimpleWaitUntilPedIsOutCar10ProcessPedEP4CPed", "_ZTV31CTaskSimpleWaitUntilPedIsOutCar", 0}, // CTaskSimpleWaitUntilPedIsOutCar::ProcessPed(CPed*)
    {"_ZN23CTaskComplexAvoidEntity13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskComplexAvoidEntity", 1}, // CTaskComplexAvoidEntity::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering13MakeAbortableEP4CPediPK6CEvent", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", 1}, // CTaskComplexAvoidOtherPedWhileWandering::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexBeInCouple13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexBeInCouple", 1}, // CTaskComplexBeInCouple::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN21CTaskComplexBeInGroup13MakeAbortableEP4CPediPK6CEvent", "_ZTV21CTaskComplexBeInGroup", 1}, // CTaskComplexBeInGroup::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN31CTaskComplexCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent", "_ZTV31CTaskComplexCarSlowBeDraggedOut", 1}, // CTaskComplexCarSlowBeDraggedOut::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN20CTaskComplexCopInCar13MakeAbortableEP4CPediPK6CEvent", "_ZTV20CTaskComplexCopInCar", 1}, // CTaskComplexCopInCar::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN27CTaskComplexDestroyCarMelee13MakeAbortableEP4CPediPK6CEvent", "_ZTV27CTaskComplexDestroyCarMelee", 1}, // CTaskComplexDestroyCarMelee::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN20CTaskComplexEnterCar13MakeAbortableEP4CPediPK6CEvent", "_ZTV20CTaskComplexEnterCar", 1}, // CTaskComplexEnterCar::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN33CTaskComplexEnterCarAsDriverTimed13MakeAbortableEP4CPediPK6CEvent", "_ZTV33CTaskComplexEnterCarAsDriverTimed", 1}, // CTaskComplexEnterCarAsDriverTimed::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN36CTaskComplexEnterCarAsPassengerTimed13MakeAbortableEP4CPediPK6CEvent", "_ZTV36CTaskComplexEnterCarAsPassengerTimed", 1}, // CTaskComplexEnterCarAsPassengerTimed::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN31CTaskComplexEvasiveDiveAndGetUp13MakeAbortableEP4CPediPK6CEvent", "_ZTV31CTaskComplexEvasiveDiveAndGetUp", 1}, // CTaskComplexEvasiveDiveAndGetUp::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskComplexFallToDeath13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskComplexFallToDeath", 1}, // CTaskComplexFallToDeath::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN24CTaskComplexFleeShooting13MakeAbortableEP4CPediPK6CEvent", "_ZTV24CTaskComplexFleeShooting", 1}, // CTaskComplexFleeShooting::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN27CTaskComplexFollowNodeRoute13MakeAbortableEP4CPediPK6CEvent", "_ZTV27CTaskComplexFollowNodeRoute", 1}, // CTaskComplexFollowNodeRoute::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN29CTaskComplexFollowPatrolRoute13MakeAbortableEP4CPediPK6CEvent", "_ZTV29CTaskComplexFollowPatrolRoute", 1}, // CTaskComplexFollowPatrolRoute::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN28CTaskComplexFollowPointRoute13MakeAbortableEP4CPediPK6CEvent", "_ZTV28CTaskComplexFollowPointRoute", 1}, // CTaskComplexFollowPointRoute::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN39CTaskComplexGoToPointAndStandStillTimed13MakeAbortableEP4CPediPK6CEvent", "_ZTV39CTaskComplexGoToPointAndStandStillTimed", 1}, // CTaskComplexGoToPointAndStandStillTimed::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN48CTaskComplexGoToPointUntilCollisionAndStandStill13MakeAbortableEP4CPediPK6CEvent", "_ZTV48CTaskComplexGoToPointUntilCollisionAndStandStill", 1}, // CTaskComplexGoToPointUntilCollisionAndStandStill::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN24CTaskComplexKillCriminal13MakeAbortableEP4CPediPK6CEvent", "_ZTV24CTaskComplexKillCriminal", 1}, // CTaskComplexKillCriminal::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN25CTaskComplexKillPedOnFoot13MakeAbortableEP4CPediPK6CEvent", "_ZTV25CTaskComplexKillPedOnFoot", 1}, // CTaskComplexKillPedOnFoot::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN20CTaskComplexLeaveCar13MakeAbortableEP4CPediPK6CEvent", "_ZTV20CTaskComplexLeaveCar", 1}, // CTaskComplexLeaveCar::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskComplexPartnerChat13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskComplexPartnerChat", 1}, // CTaskComplexPartnerChat::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexPassObject13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexPassObject", 1}, // CTaskComplexPassObject::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE", 1}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN21CTaskComplexUseEffect13MakeAbortableEP4CPediPK6CEvent", "_ZTV21CTaskComplexUseEffect", 1}, // CTaskComplexUseEffect::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN26CTaskComplexUseMobilePhone13MakeAbortableEP4CPediPK6CEvent", "_ZTV26CTaskComplexUseMobilePhone", 1}, // CTaskComplexUseMobilePhone::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskComplexUseSequence13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskComplexUseSequence", 1}, // CTaskComplexUseSequence::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskComplexUseSwatRope13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskComplexUseSwatRope", 1}, // CTaskComplexUseSwatRope::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskGoToVehicleAndLean13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskGoToVehicleAndLean", 1}, // CTaskGoToVehicleAndLean::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskInteriorSitInChair13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskInteriorSitInChair", 1}, // CTaskInteriorSitInChair::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN25CTaskSimpleAchieveHeading13MakeAbortableEP4CPediPK6CEvent", "_ZTV25CTaskSimpleAchieveHeading", 1}, // CTaskSimpleAchieveHeading::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN20CTaskSimpleArrestPed13MakeAbortableEP4CPediPK6CEvent", "_ZTV20CTaskSimpleArrestPed", 1}, // CTaskSimpleArrestPed::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN33CTaskSimpleCarCloseDoorFromInside13MakeAbortableEP4CPediPK6CEvent", "_ZTV33CTaskSimpleCarCloseDoorFromInside", 1}, // CTaskSimpleCarCloseDoorFromInside::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortableEP4CPediPK6CEvent", "_ZTV34CTaskSimpleCarCloseDoorFromOutside", 1}, // CTaskSimpleCarCloseDoorFromOutside::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN19CTaskSimpleCarDrive13MakeAbortableEP4CPediPK6CEvent", "_ZTV19CTaskSimpleCarDrive", 1}, // CTaskSimpleCarDrive::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN21CTaskSimpleCarFallOut13MakeAbortableEP4CPediPK6CEvent", "_ZTV21CTaskSimpleCarFallOut", 1}, // CTaskSimpleCarFallOut::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN33CTaskSimpleCarOpenDoorFromOutside13MakeAbortableEP4CPediPK6CEvent", "_ZTV33CTaskSimpleCarOpenDoorFromOutside", 1}, // CTaskSimpleCarOpenDoorFromOutside::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN27CTaskSimpleCarSetTempAction13MakeAbortableEP4CPediPK6CEvent", "_ZTV27CTaskSimpleCarSetTempAction", 1}, // CTaskSimpleCarSetTempAction::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN30CTaskSimpleCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent", "_ZTV30CTaskSimpleCarSlowBeDraggedOut", 1}, // CTaskSimpleCarSlowBeDraggedOut::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN28CTaskSimpleCarSlowDragPedOut13MakeAbortableEP4CPediPK6CEvent", "_ZTV28CTaskSimpleCarSlowDragPedOut", 1}, // CTaskSimpleCarSlowDragPedOut::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN14CTaskSimpleDie13MakeAbortableEP4CPediPK6CEvent", "_ZTV14CTaskSimpleDie", 1}, // CTaskSimpleDie::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN15CTaskSimpleDuck13MakeAbortableEP4CPediPK6CEvent", "_ZTV15CTaskSimpleDuck", 1}, // CTaskSimpleDuck::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN33CTaskSimpleDuckWhileShotsWhizzing13MakeAbortableEP4CPediPK6CEvent", "_ZTV33CTaskSimpleDuckWhileShotsWhizzing", 1}, // CTaskSimpleDuckWhileShotsWhizzing::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN17CTaskSimpleFacial13MakeAbortableEP4CPediPK6CEvent", "_ZTV17CTaskSimpleFacial", 1}, // CTaskSimpleFacial::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN15CTaskSimpleFall13MakeAbortableEP4CPediPK6CEvent", "_ZTV15CTaskSimpleFall", 1}, // CTaskSimpleFall::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN16CTaskSimpleFight13MakeAbortableEP4CPediPK6CEvent", "_ZTV16CTaskSimpleFight", 1}, // CTaskSimpleFight::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN26CTaskSimpleFightingControl13MakeAbortableEP4CPediPK6CEvent", "_ZTV26CTaskSimpleFightingControl", 1}, // CTaskSimpleFightingControl::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN22CTaskSimpleGangDriveBy13MakeAbortableEP4CPediPK6CEvent", "_ZTV22CTaskSimpleGangDriveBy", 1}, // CTaskSimpleGangDriveBy::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN16CTaskSimpleGetUp13MakeAbortableEP4CPediPK6CEvent", "_ZTV16CTaskSimpleGetUp", 1}, // CTaskSimpleGetUp::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN20CTaskSimpleGoToPoint13MakeAbortableEP4CPediPK6CEvent", "_ZTV20CTaskSimpleGoToPoint", 1}, // CTaskSimpleGoToPoint::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN24CTaskSimpleGoToPointFine13MakeAbortableEP4CPediPK6CEvent", "_ZTV24CTaskSimpleGoToPointFine", 1}, // CTaskSimpleGoToPointFine::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN21CTaskSimpleGunControl13MakeAbortableEP4CPediPK6CEvent", "_ZTV21CTaskSimpleGunControl", 1}, // CTaskSimpleGunControl::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN21CTaskSimpleHoldEntity13MakeAbortableEP4CPediPK6CEvent", "_ZTV21CTaskSimpleHoldEntity", 1}, // CTaskSimpleHoldEntity::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN18CTaskSimpleIKChain13MakeAbortableEP4CPediPK6CEvent", "_ZTV18CTaskSimpleIKChain", 1}, // CTaskSimpleIKChain::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN20CTaskSimpleIKManager13MakeAbortableEP4CPediPK6CEvent", "_ZTV20CTaskSimpleIKManager", 1}, // CTaskSimpleIKManager::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN18CTaskSimpleJetPack13MakeAbortableEP4CPediPK6CEvent", "_ZTV18CTaskSimpleJetPack", 1}, // CTaskSimpleJetPack::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskSimplePlayerOnFoot13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskSimplePlayerOnFoot", 1}, // CTaskSimplePlayerOnFoot::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN18CTaskSimpleSitIdle13MakeAbortableEP4CPediPK6CEvent", "_ZTV18CTaskSimpleSitIdle", 1}, // CTaskSimpleSitIdle::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN15CTaskSimpleSwim13MakeAbortableEP4CPediPK6CEvent", "_ZTV15CTaskSimpleSwim", 1}, // CTaskSimpleSwim::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN23CTaskSimpleThrowControl13MakeAbortableEP4CPediPK6CEvent", "_ZTV23CTaskSimpleThrowControl", 1}, // CTaskSimpleThrowControl::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN16CTaskSimpleTired13MakeAbortableEP4CPediPK6CEvent", "_ZTV16CTaskSimpleTired", 1}, // CTaskSimpleTired::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN17CTaskSimpleUseGun13MakeAbortableEP4CPediPK6CEvent", "_ZTV17CTaskSimpleUseGun", 1}, // CTaskSimpleUseGun::MakeAbortable(CPed*, int, CEvent const*)
    {"_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed", "_ZTV20CTaskSimpleArrestPed", 0}, // CTaskSimpleArrestPed::StartAnim(CPed*)
    {"_ZN16CTaskSimpleBeHit9StartAnimEP4CPed", "_ZTV16CTaskSimpleBeHit", 0}, // CTaskSimpleBeHit::StartAnim(CPed*)
    {"_ZN27CTaskSimpleBeHitWhileMoving9StartAnimEP4CPed", "_ZTV27CTaskSimpleBeHitWhileMoving", 0}, // CTaskSimpleBeHitWhileMoving::StartAnim(CPed*)
    {"_ZN27CTaskSimpleBeKickedOnGround9StartAnimEP4CPed", "_ZTV27CTaskSimpleBeKickedOnGround", 0}, // CTaskSimpleBeKickedOnGround::StartAnim(CPed*)
    {"_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed", "_ZTV19CTaskSimpleCarAlign", 0}, // CTaskSimpleCarAlign::StartAnim(CPed const*)
    {"_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed", "_ZTV33CTaskSimpleCarCloseDoorFromInside", 0}, // CTaskSimpleCarCloseDoorFromInside::StartAnim(CPed const*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed", "_ZTV34CTaskSimpleCarCloseDoorFromOutside", 0}, // CTaskSimpleCarCloseDoorFromOutside::StartAnim(CPed const*)
    {"_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed", "_ZTV21CTaskSimpleCarFallOut", 0}, // CTaskSimpleCarFallOut::StartAnim(CPed const*)
    {"_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed", "_ZTV19CTaskSimpleCarGetIn", 0}, // CTaskSimpleCarGetIn::StartAnim(CPed const*)
    {"_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed", "_ZTV20CTaskSimpleCarGetOut", 0}, // CTaskSimpleCarGetOut::StartAnim(CPed const*)
    {"_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed", "_ZTV21CTaskSimpleCarJumpOut", 0}, // CTaskSimpleCarJumpOut::StartAnim(CPed const*)
    {"_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed", "_ZTV33CTaskSimpleCarOpenDoorFromOutside", 0}, // CTaskSimpleCarOpenDoorFromOutside::StartAnim(CPed const*)
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed", "_ZTV39CTaskSimpleCarOpenLockedDoorFromOutside", 0}, // CTaskSimpleCarOpenLockedDoorFromOutside::StartAnim(CPed const*)
    {"_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed", "_ZTV21CTaskSimpleCarShuffle", 0}, // CTaskSimpleCarShuffle::StartAnim(CPed const*)
    {"_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed", "_ZTV30CTaskSimpleCarSlowBeDraggedOut", 0}, // CTaskSimpleCarSlowBeDraggedOut::StartAnim(CPed const*)
    {"_ZN28CTaskSimpleCarSlowDragPedOut9StartAnimEPK4CPed", "_ZTV28CTaskSimpleCarSlowDragPedOut", 0}, // CTaskSimpleCarSlowDragPedOut::StartAnim(CPed const*)
    {"_ZN16CTaskSimpleClimb9StartAnimEP4CPed", "_ZTV16CTaskSimpleClimb", 0}, // CTaskSimpleClimb::StartAnim(CPed*)
    {"_ZN14CTaskSimpleDie9StartAnimEP4CPed", "_ZTV14CTaskSimpleDie", 0}, // CTaskSimpleDie::StartAnim(CPed*)
    {"_ZN22CTaskSimpleEvasiveDive9StartAnimEP4CPed", "_ZTV22CTaskSimpleEvasiveDive", 0}, // CTaskSimpleEvasiveDive::StartAnim(CPed*)
    {"_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed", "_ZTV22CTaskSimpleEvasiveStep", 0}, // CTaskSimpleEvasiveStep::StartAnim(CPed*)
    {"_ZN15CTaskSimpleFall9StartAnimEP4CPed", "_ZTV15CTaskSimpleFall", 0}, // CTaskSimpleFall::StartAnim(CPed*)
    {"_ZN16CTaskSimpleGetUp9StartAnimEP4CPed", "_ZTV16CTaskSimpleGetUp", 0}, // CTaskSimpleGetUp::StartAnim(CPed*)
    {"_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed", "_ZTV18CTaskSimpleGiveCPR", 0}, // CTaskSimpleGiveCPR::StartAnim(CPed*)
    {"_ZN18CTaskSimpleHitHead9StartAnimEP4CPed", "_ZTV18CTaskSimpleHitHead", 0}, // CTaskSimpleHitHead::StartAnim(CPed*)
    {"_ZN21CTaskSimpleHoldEntity9StartAnimEP4CPed", "_ZTV21CTaskSimpleHoldEntity", 0}, // CTaskSimpleHoldEntity::StartAnim(CPed*)
    {"_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed", "_ZTV21CTaskSimplePickUpBike", 0}, // CTaskSimplePickUpBike::StartAnim(CPed const*)
    {"_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed", "_ZTV29CTaskSimplePlayHandSignalAnim", 0}, // CTaskSimplePlayHandSignalAnim::StartAnim(CPed*)
    {"_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed", "_ZTV18CTaskSimpleRunAnim", 0}, // CTaskSimpleRunAnim::StartAnim(CPed*)
    {"_ZN30CTaskSimpleRunAnimLoopedMiddle9StartAnimEP4CPed", "_ZTV30CTaskSimpleRunAnimLoopedMiddle", 0}, // CTaskSimpleRunAnimLoopedMiddle::StartAnim(CPed*)
    {"_ZN23CTaskSimpleRunNamedAnim9StartAnimEP4CPed", "_ZTV23CTaskSimpleRunNamedAnim", 0}, // CTaskSimpleRunNamedAnim::StartAnim(CPed*)
    {"_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed", "_ZTV23CTaskSimpleRunTimedAnim", 0}, // CTaskSimpleRunTimedAnim::StartAnim(CPed*)
    {"_ZN20CTaskSimpleShakeFist9StartAnimEP4CPed", "_ZTV20CTaskSimpleShakeFist", 0}, // CTaskSimpleShakeFist::StartAnim(CPed*)
    {"_ZN18CTaskSimpleSitDown9StartAnimEP4CPed", "_ZTV18CTaskSimpleSitDown", 0}, // CTaskSimpleSitDown::StartAnim(CPed*)
    {"_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed", "_ZTV18CTaskSimpleSitIdle", 0}, // CTaskSimpleSitIdle::StartAnim(CPed*)
    {"_ZN18CTaskSimpleStandUp9StartAnimEP4CPed", "_ZTV18CTaskSimpleStandUp", 0}, // CTaskSimpleStandUp::StartAnim(CPed*)
    {"_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed", "_ZTV26CTaskSimpleThrowProjectile", 0}, // CTaskSimpleThrowProjectile::StartAnim(CPed*)
    {"_ZN16CTaskSimpleTired9StartAnimEP4CPed", "_ZTV16CTaskSimpleTired", 0}, // CTaskSimpleTired::StartAnim(CPed*)
    {"_ZN18CTaskSimpleTurn1809StartAnimEP4CPed", "_ZTV18CTaskSimpleTurn180", 0}, // CTaskSimpleTurn180::StartAnim(CPed*)
    {"_ZN17CTaskSimpleUseGun9StartAnimEP4CPed", "_ZTV17CTaskSimpleUseGun", 0}, // CTaskSimpleUseGun::StartAnim(CPed*)
    {"_ZN21CTaskSimpleBikeJacked14SetPedPositionEP4CPed", "_ZTV21CTaskSimpleBikeJacked", 0}, // CTaskSimpleBikeJacked::SetPedPosition(CPed*)
    {"_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed", "_ZTV19CTaskSimpleCarAlign", 0}, // CTaskSimpleCarAlign::SetPedPosition(CPed*)
    {"_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed", "_ZTV33CTaskSimpleCarCloseDoorFromInside", 0}, // CTaskSimpleCarCloseDoorFromInside::SetPedPosition(CPed*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed", "_ZTV34CTaskSimpleCarCloseDoorFromOutside", 0}, // CTaskSimpleCarCloseDoorFromOutside::SetPedPosition(CPed*)
    {"_ZN19CTaskSimpleCarDrive14SetPedPositionEP4CPed", "_ZTV19CTaskSimpleCarDrive", 0}, // CTaskSimpleCarDrive::SetPedPosition(CPed*)
    {"_ZN21CTaskSimpleCarFallOut14SetPedPositionEP4CPed", "_ZTV21CTaskSimpleCarFallOut", 0}, // CTaskSimpleCarFallOut::SetPedPosition(CPed*)
    {"_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed", "_ZTV19CTaskSimpleCarGetIn", 0}, // CTaskSimpleCarGetIn::SetPedPosition(CPed*)
    {"_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed", "_ZTV20CTaskSimpleCarGetOut", 0}, // CTaskSimpleCarGetOut::SetPedPosition(CPed*)
    {"_ZN21CTaskSimpleCarJumpOut14SetPedPositionEP4CPed", "_ZTV21CTaskSimpleCarJumpOut", 0}, // CTaskSimpleCarJumpOut::SetPedPosition(CPed*)
    {"_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed", "_ZTV33CTaskSimpleCarOpenDoorFromOutside", 0}, // CTaskSimpleCarOpenDoorFromOutside::SetPedPosition(CPed*)
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed", "_ZTV39CTaskSimpleCarOpenLockedDoorFromOutside", 0}, // CTaskSimpleCarOpenLockedDoorFromOutside::SetPedPosition(CPed*)
    {"_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed", "_ZTV21CTaskSimpleCarShuffle", 0}, // CTaskSimpleCarShuffle::SetPedPosition(CPed*)
    {"_ZN30CTaskSimpleCarSlowBeDraggedOut14SetPedPositionEP4CPed", "_ZTV30CTaskSimpleCarSlowBeDraggedOut", 0}, // CTaskSimpleCarSlowBeDraggedOut::SetPedPosition(CPed*)
    {"_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed", "_ZTV28CTaskSimpleCarSlowDragPedOut", 0}, // CTaskSimpleCarSlowDragPedOut::SetPedPosition(CPed*)
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse14SetPedPositionEP4CPed", "_ZTV37CTaskSimpleCarWaitForDoorNotToBeInUse", 0}, // CTaskSimpleCarWaitForDoorNotToBeInUse::SetPedPosition(CPed*)
    {"_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed", "_ZTV28CTaskSimpleCarWaitToSlowDown", 0}, // CTaskSimpleCarWaitToSlowDown::SetPedPosition(CPed*)
    {"_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed", "_ZTV21CTaskSimpleHoldEntity", 0}, // CTaskSimpleHoldEntity::SetPedPosition(CPed*)
    {"_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed", "_ZTV21CTaskSimplePickUpBike", 0}, // CTaskSimplePickUpBike::SetPedPosition(CPed*)
    {"_ZN17CTaskSimpleUseGun14SetPedPositionEP4CPed", "_ZTV17CTaskSimpleUseGun", 0}, // CTaskSimpleUseGun::SetPedPosition(CPed*)
    {"_ZN22CTaskComplexBeInCouple10AbortArmIKEP4CPed", "_ZTV22CTaskComplexBeInCouple", 0}, // CTaskComplexBeInCouple::AbortArmIK(CPed*)
    {"_ZN15CTaskSimpleDuck23AbortBecauseOfOtherDuckEP4CPed", "_ZTV15CTaskSimpleDuck", 0}, // CTaskSimpleDuck::AbortBecauseOfOtherDuck(CPed*)
    {"_ZN25CTaskComplexKillPedOnFoot7AbortIKEP4CPed", "_ZTV25CTaskComplexKillPedOnFoot", 0}, // CTaskComplexKillPedOnFoot::AbortIK(CPed*)
    {"_ZN22CTaskComplexPassObject7AbortIKEP4CPed", "_ZTV22CTaskComplexPassObject", 0}, // CTaskComplexPassObject::AbortIK(CPed*)
    {"_ZN19CTaskSimpleCarDrive7AbortIKEP4CPed", "_ZTV19CTaskSimpleCarDrive", 0}, // CTaskSimpleCarDrive::AbortIK(CPed*)
    {"_ZN17CTaskSimpleUseGun7AbortIKEP4CPed", "_ZTV17CTaskSimpleUseGun", 0}, // CTaskSimpleUseGun::AbortIK(CPed*)
    {"_ZN23CTaskComplexUseSwatRope13AbortUrgentlyEP4CPed", "_ZTV23CTaskComplexUseSwatRope", 0}, // CTaskComplexUseSwatRope::AbortUrgently(CPed*)
    {"_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed", "_ZTV22CTaskSimpleGangDriveBy", 0}, // CTaskSimpleGangDriveBy::AimGun(CPed*)
    {"_ZN17CTaskSimpleUseGun6AimGunEP4CPed", "_ZTV17CTaskSimpleUseGun", 0}, // CTaskSimpleUseGun::AimGun(CPed*)
    {"_ZN16CTaskSimpleInAir17ApplyRollAndPitchEP4CPed", "_ZTV16CTaskSimpleInAir", 0}, // CTaskSimpleInAir::ApplyRollAndPitch(CPed*)
    {"_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::ApplyRollAndPitch(CPed*)
    {"_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed", "_ZTV15CTaskSimpleSwim", 0}, // CTaskSimpleSwim::ApplyRollAndPitch(CPed*)
    {"_ZN26CTaskSimpleFightingControl15CalcMoveCommandEP4CPed", "_ZTV26CTaskSimpleFightingControl", 0}, // CTaskSimpleFightingControl::CalcMoveCommand(CPed*)
    {"_ZN23CTaskComplexTrackEntity13CalcMoveRatioEP4CPed", "_ZTV23CTaskComplexTrackEntity", 0}, // CTaskComplexTrackEntity::CalcMoveRatio(CPed*)
    {"_ZN23CTaskComplexTrackEntity13CalcTargetPosEP4CPed", "_ZTV23CTaskComplexTrackEntity", 0}, // CTaskComplexTrackEntity::CalcTargetPos(CPed*)
    {"_ZN23CTaskGoToVehicleAndLean13CalcTargetPosEP4CPed", "_ZTV23CTaskGoToVehicleAndLean", 0}, // CTaskGoToVehicleAndLean::CalcTargetPos(CPed*)
    {"_ZN27CTaskComplexDestroyCarArmed32CalculateSearchPositionAndRangesEP4CPed", "_ZTV27CTaskComplexDestroyCarArmed", 0}, // CTaskComplexDestroyCarArmed::CalculateSearchPositionAndRanges(CPed*)
    {"_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed", "_ZTV27CTaskComplexDestroyCarMelee", 0}, // CTaskComplexDestroyCarMelee::CalculateSearchPositionAndRanges(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootMelee32CalculateSearchPositionAndRangesEP4CPed", "_ZTV30CTaskComplexKillPedOnFootMelee", 0}, // CTaskComplexKillPedOnFootMelee::CalculateSearchPositionAndRanges(CPed*)
    {"_ZN15CTaskSimpleDuck10CanPedDuckEP4CPed", "_ZTV15CTaskSimpleDuck", 0}, // CTaskSimpleDuck::CanPedDuck(CPed*)
    {"_ZN24CTaskComplexKillCriminal12ChangeTargetEP4CPed", "_ZTV24CTaskComplexKillCriminal", 0}, // CTaskComplexKillCriminal::ChangeTarget(CPed*)
    {"_ZN16CTaskSimpleFight14ChooseAttackAIEP4CPed", "_ZTV16CTaskSimpleFight", 0}, // CTaskSimpleFight::ChooseAttackAI(CPed*)
    {"_ZN16CTaskSimpleFight18ChooseAttackPlayerEP4CPed", "_ZTV16CTaskSimpleFight", 0}, // CTaskSimpleFight::ChooseAttackPlayer(CPed*)
    {"_ZN21CTaskSimpleHoldEntity19ChoosePutDownHeightEP4CPed", "_ZTV21CTaskSimpleHoldEntity", 0}, // CTaskSimpleHoldEntity::ChoosePutDownHeight(CPed*)
    {"_ZN23CScriptedBrainTaskStore5ClearEP4CPed", "_ZTV23CScriptedBrainTaskStore", 0}, // CScriptedBrainTaskStore::Clear(CPed*)
    {"_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed", "_ZTV17CTaskSimpleUseGun", 0}, // CTaskSimpleUseGun::ClearAnim(CPed*)
    {"_ZN25CTaskComplexPolicePursuit12ClearPursuitEP4CPed", "_ZTV25CTaskComplexPolicePursuit", 0}, // CTaskComplexPolicePursuit::ClearPursuit(CPed*)
    {"_ZNK26CTaskComplexSmartFleePoint14ComputeFleeDirEP4CPed", "_ZTV26CTaskComplexSmartFleePoint", 0}, // CTaskComplexSmartFleePoint::ComputeFleeDir(CPed*) const
    {"_ZN27CTaskComplexFollowNodeRoute16ComputePathNodesEPK4CPed", "_ZTV27CTaskComplexFollowNodeRoute", 0}, // CTaskComplexFollowNodeRoute::ComputePathNodes(CPed const*)
    {"_ZN24CTaskComplexWalkRoundCar12ComputeRouteEPK4CPed", "_ZTV24CTaskComplexWalkRoundCar", 0}, // CTaskComplexWalkRoundCar::ComputeRoute(CPed const*)
    {"_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed", "_ZTV27CTaskComplexWalkRoundObject", 0}, // CTaskComplexWalkRoundObject::ComputeRoute(CPed*)
    {"_ZN24CTaskComplexWalkRoundCar23ComputeRouteRoundBigCarEPK4CPed", "_ZTV24CTaskComplexWalkRoundCar", 0}, // CTaskComplexWalkRoundCar::ComputeRouteRoundBigCar(CPed const*)
    {"_ZN24CTaskComplexWalkRoundCar25ComputeRouteRoundSmallCarEPK4CPed", "_ZTV24CTaskComplexWalkRoundCar", 0}, // CTaskComplexWalkRoundCar::ComputeRouteRoundSmallCar(CPed const*)
    {"_ZN20CTaskComplexLeaveCar17ComputeTargetDoorEP4CPed", "_ZTV20CTaskComplexLeaveCar", 0}, // CTaskComplexLeaveCar::ComputeTargetDoor(CPed*)
    {"_ZNK35CTaskComplexTurnToFaceEntityOrCoord20ComputeTargetHeadingEP4CPed", "_ZTV35CTaskComplexTurnToFaceEntityOrCoord", 0}, // CTaskComplexTurnToFaceEntityOrCoord::ComputeTargetHeading(CPed*) const
    {"_ZNK18CTaskComplexWander20ComputeTargetHeadingEPK4CPed", "_ZTV18CTaskComplexWander", 0}, // CTaskComplexWander::ComputeTargetHeading(CPed const*) const
    {"_ZN21CTaskComplexFleePoint18ComputeTargetPointEPK4CPed", "_ZTV21CTaskComplexFleePoint", 0}, // CTaskComplexFleePoint::ComputeTargetPoint(CPed const*)
    {"_ZN18CTaskSimpleIKChain13CreateIKChainEP4CPed", "_ZTV18CTaskSimpleIKChain", 0}, // CTaskSimpleIKChain::CreateIKChain(CPed*)
    {"_ZN19CTaskSimpleIKLookAt13CreateIKChainEP4CPed", "_ZTV19CTaskSimpleIKLookAt", 0}, // CTaskSimpleIKLookAt::CreateIKChain(CPed*)
    {"_ZN21CTaskSimpleIKPointArm13CreateIKChainEP4CPed", "_ZTV21CTaskSimpleIKPointArm", 0}, // CTaskSimpleIKPointArm::CreateIKChain(CPed*)
    {"_ZN20CTaskComplexEnterCar37CreateNextSubTask_AfterSimpleCarAlignEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::CreateNextSubTask_AfterSimpleCarAlign(CPed*)
    {"_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed", "_ZTV24CTaskComplexWalkRoundCar", 0}, // CTaskComplexWalkRoundCar::CreateRouteTask(CPed*)
    {"_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed", "_ZTV27CTaskComplexWalkRoundObject", 0}, // CTaskComplexWalkRoundObject::CreateRouteTask(CPed const*) const
    {"_ZNK20CTaskComplexCarDrive27CreateSubTaskCannotGetInCarEP4CPed", "_ZTV20CTaskComplexCarDrive", 0}, // CTaskComplexCarDrive::CreateSubTaskCannotGetInCar(CPed*) const
    {"_ZNK26CTaskComplexCarDriveWander27CreateSubTaskCannotGetInCarEP4CPed", "_ZTV26CTaskComplexCarDriveWander", 0}, // CTaskComplexCarDriveWander::CreateSubTaskCannotGetInCar(CPed*) const
    {"_ZNK24CTaskComplexDriveToPoint27CreateSubTaskCannotGetInCarEP4CPed", "_ZTV24CTaskComplexDriveToPoint", 0}, // CTaskComplexDriveToPoint::CreateSubTaskCannotGetInCar(CPed*) const
    {"_ZN31CTaskComplexCarSlowBeDraggedOut33CreateTaskUtilityLineUpPedWithCarEP4CPed", "_ZTV31CTaskComplexCarSlowBeDraggedOut", 0}, // CTaskComplexCarSlowBeDraggedOut::CreateTaskUtilityLineUpPedWithCar(CPed*)
    {"_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::CreateTaskUtilityLineUpPedWithCar(CPed*)
    {"_ZN20CTaskComplexLeaveCar33CreateTaskUtilityLineUpPedWithCarEP4CPed", "_ZTV20CTaskComplexLeaveCar", 0}, // CTaskComplexLeaveCar::CreateTaskUtilityLineUpPedWithCar(CPed*)
    {"_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed", "_ZTV24CTaskComplexShuffleSeats", 0}, // CTaskComplexShuffleSeats::CreateTaskUtilityLineUpPedWithCar(CPed*)
    {"_ZNK25CTaskSimpleKillPedWithCar15DamageCarBonnetEPK4CPed", "_ZTV25CTaskSimpleKillPedWithCar", 0}, // CTaskSimpleKillPedWithCar::DamageCarBonnet(CPed const*) const
    {"_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::DoJetPackEffect(CPed*)
    {"_ZN23CTaskGoToVehicleAndLean8DoTidyUpEP4CPed", "_ZTV23CTaskGoToVehicleAndLean", 0}, // CTaskGoToVehicleAndLean::DoTidyUp(CPed*)
    {"_ZN20CTaskComplexCarDrive5DriveEP4CPed", "_ZTV20CTaskComplexCarDrive", 0}, // CTaskComplexCarDrive::Drive(CPed*)
    {"_ZN24CTaskComplexDriveToPoint5DriveEP4CPed", "_ZTV24CTaskComplexDriveToPoint", 0}, // CTaskComplexDriveToPoint::Drive(CPed*)
    {"_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::DropJetPack(CPed*)
    {"_ZN26CTaskComplexUseWaterCannon14ExtinguishFireEP4CPed", "_ZTV26CTaskComplexUseWaterCannon", 0}, // CTaskComplexUseWaterCannon::ExtinguishFire(CPed*)
    {"_ZN32CTaskComplexExtinguishFireOnFoot15FindNearestFireEP4CPed", "_ZTV32CTaskComplexExtinguishFireOnFoot", 0}, // CTaskComplexExtinguishFireOnFoot::FindNearestFire(CPed*)
    {"_ZN16CTaskSimpleFight18FindTargetOnGroundEP4CPed", "_ZTV16CTaskSimpleFight", 0}, // CTaskSimpleFight::FindTargetOnGround(CPed*)
    {"_ZN24CTaskSimpleGoToPointFine6FinishEP4CPed", "_ZTV24CTaskSimpleGoToPointFine", 0}, // CTaskSimpleGoToPointFine::Finish(CPed*)
    {"_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed", "_ZTV22CTaskSimpleGangDriveBy", 0}, // CTaskSimpleGangDriveBy::FireGun(CPed*)
    {"_ZN19CTaskSimpleCarAlign10FixHeadingEP4CPed", "_ZTV19CTaskSimpleCarAlign", 0}, // CTaskSimpleCarAlign::FixHeading(CPed*)
    {"_ZN30CTaskComplexPlayHandSignalAnim15GetAnimIdForPedEP4CPed", "_ZTV30CTaskComplexPlayHandSignalAnim", 0}, // CTaskComplexPlayHandSignalAnim::GetAnimIdForPed(CPed*)
    {"_ZNK36CTaskComplexSeekCoverUntilTargetDead11GetCoverPedEP4CPed", "_ZTV36CTaskComplexSeekCoverUntilTargetDead", 0}, // CTaskComplexSeekCoverUntilTargetDead::GetCoverPed(CPed*) const
    {"_ZN22CTaskComplexWanderGang19GetDistanceSqToNodeEP4CPed", "_ZTV22CTaskComplexWanderGang", 0}, // CTaskComplexWanderGang::GetDistanceSqToNode(CPed*)
    {"_ZN22CTaskComplexGangLeader12GetDrinkAnimEP4CPed", "_ZTV22CTaskComplexGangLeader", 0}, // CTaskComplexGangLeader::GetDrinkAnim(CPed*)
    {"_ZN27CTaskComplexFollowNodeRoute15GetLastWaypointEP4CPed", "_ZTV27CTaskComplexFollowNodeRoute", 0}, // CTaskComplexFollowNodeRoute::GetLastWaypoint(CPed*)
    {"_ZN28CTaskComplexFollowPointRoute15GetLastWaypointEP4CPed", "_ZTV28CTaskComplexFollowPointRoute", 0}, // CTaskComplexFollowPointRoute::GetLastWaypoint(CPed*)
    {"_ZNK27CTaskComplexExtinguishFires14GetNearestFireEP4CPed", "_ZTV27CTaskComplexExtinguishFires", 0}, // CTaskComplexExtinguishFires::GetNearestFire(CPed*) const
    {"_ZN27CTaskComplexFollowNodeRoute15GetNextWaypointEP4CPed", "_ZTV27CTaskComplexFollowNodeRoute", 0}, // CTaskComplexFollowNodeRoute::GetNextWaypoint(CPed*)
    {"_ZN28CTaskComplexFollowPointRoute15GetNextWaypointEP4CPed", "_ZTV28CTaskComplexFollowPointRoute", 0}, // CTaskComplexFollowPointRoute::GetNextWaypoint(CPed*)
    {"_ZN22CTaskComplexBeInCouple14GetPartnerSideEP4CPed", "_ZTV22CTaskComplexBeInCouple", 0}, // CTaskComplexBeInCouple::GetPartnerSide(CPed*)
    {"_ZN22CTaskComplexGangLeader12GetSmokeAnimEP4CPed", "_ZTV22CTaskComplexGangLeader", 0}, // CTaskComplexGangLeader::GetSmokeAnim(CPed*)
    {"_ZN16CTaskSimpleFight15GetStrikeDamageEP4CPed", "_ZTV16CTaskSimpleFight", 0}, // CTaskSimpleFight::GetStrikeDamage(CPed*)
    {"_ZN22CTaskGangHassleVehicle16GetTargetHeadingEP4CPed", "_ZTV22CTaskGangHassleVehicle", 0}, // CTaskGangHassleVehicle::GetTargetHeading(CPed*)
    {"_ZN23CScriptedBrainTaskStore7GetTaskEPK4CPed", "_ZTV23CScriptedBrainTaskStore", 0}, // CScriptedBrainTaskStore::GetTask(CPed const*)
    {"_ZN15CTaskSimpleGoTo16HasCircledTargetEP4CPed", "_ZTV15CTaskSimpleGoTo", 0}, // CTaskSimpleGoTo::HasCircledTarget(CPed*)
    {"_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed", "_ZTV15CTaskSimpleJump", 0}, // CTaskSimpleJump::HasPedHitHead(CPed*)
    {"_ZNK25CTaskComplexHitPedWithCar11HitHurtsPedEP4CPed", "_ZTV25CTaskComplexHitPedWithCar", 0}, // CTaskComplexHitPedWithCar::HitHurtsPed(CPed*) const
    {"_ZNK25CTaskComplexHitPedWithCar11HitKillsPedEP4CPed", "_ZTV25CTaskComplexHitPedWithCar", 0}, // CTaskComplexHitPedWithCar::HitKillsPed(CPed*) const
    {"_ZN19CTaskComplexPartner19IsPartnerStillValidEP4CPed", "_ZTV19CTaskComplexPartner", 0}, // CTaskComplexPartner::IsPartnerStillValid(CPed*)
    {"_ZNK30CTaskComplexKillPedOnFootArmed23IsPedInLeaderFiringLineEP4CPed", "_ZTV30CTaskComplexKillPedOnFootArmed", 0}, // CTaskComplexKillPedOnFootArmed::IsPedInLeaderFiringLine(CPed*) const
    {"_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPed", "_ZTV24CTaskComplexDriveToPoint", 0}, // CTaskComplexDriveToPoint::IsTargetBlocked(CPed*) const
    {"_ZN15CTaskSimpleJump6LaunchEP4CPed", "_ZTV15CTaskSimpleJump", 0}, // CTaskSimpleJump::Launch(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootArmed25LineOfSightClearForAttackEP4CPed", "_ZTV30CTaskComplexKillPedOnFootArmed", 0}, // CTaskComplexKillPedOnFootArmed::LineOfSightClearForAttack(CPed*)
    {"_ZN21CTaskComplexWanderCop16LookForCarAlarmsEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::LookForCarAlarms(CPed*)
    {"_ZN26CTaskComplexWanderCriminal18LookForCarsToStealEP4CPed", "_ZTV26CTaskComplexWanderCriminal", 0}, // CTaskComplexWanderCriminal::LookForCarsToSteal(CPed*)
    {"_ZN26CTaskComplexWanderStandard19LookForChatPartnersEP4CPed", "_ZTV26CTaskComplexWanderStandard", 0}, // CTaskComplexWanderStandard::LookForChatPartners(CPed*)
    {"_ZN21CTaskComplexWanderCop16LookForCriminalsEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::LookForCriminals(CPed*)
    {"_ZN26CTaskComplexWanderStandard18LookForGangMembersEP4CPed", "_ZTV26CTaskComplexWanderStandard", 0}, // CTaskComplexWanderStandard::LookForGangMembers(CPed*)
    {"_ZN26CTaskComplexWanderStandard15LookForSexyCarsEP4CPed", "_ZTV26CTaskComplexWanderStandard", 0}, // CTaskComplexWanderStandard::LookForSexyCars(CPed*)
    {"_ZN21CTaskComplexWanderCop20LookForStolenCopCarsEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::LookForStolenCopCars(CPed*)
    {"_ZN22CTaskSimpleGangDriveBy13LookForTargetEP4CPed", "_ZTV22CTaskSimpleGangDriveBy", 0}, // CTaskSimpleGangDriveBy::LookForTarget(CPed*)
    {"_ZN22CTaskSimpleGangDriveBy10ManageAnimEP4CPed", "_ZTV22CTaskSimpleGangDriveBy", 0}, // CTaskSimpleGangDriveBy::ManageAnim(CPed*)
    {"_ZN22CTaskSimpleStealthKill10ManageAnimEP4CPed", "_ZTV22CTaskSimpleStealthKill", 0}, // CTaskSimpleStealthKill::ManageAnim(CPed*)
    {"_ZN21CTaskComplexBeInGroup20MonitorMainGroupTaskEP4CPed", "_ZTV21CTaskComplexBeInGroup", 0}, // CTaskComplexBeInGroup::MonitorMainGroupTask(CPed*)
    {"_ZN21CTaskComplexBeInGroup25MonitorSecondaryGroupTaskEP4CPed", "_ZTV21CTaskComplexBeInGroup", 0}, // CTaskComplexBeInGroup::MonitorSecondaryGroupTask(CPed*)
    {"_ZN23CTaskSimpleRunNamedAnim17OffsetPedPositionEP4CPed", "_ZTV23CTaskSimpleRunNamedAnim", 0}, // CTaskSimpleRunNamedAnim::OffsetPedPosition(CPed*)
    {"_ZN25CTaskComplexPolicePursuit14PersistPursuitEP4CPed", "_ZTV25CTaskComplexPolicePursuit", 0}, // CTaskComplexPolicePursuit::PersistPursuit(CPed*)
    {"_ZN22CTaskSimpleGangDriveBy12PlayerTargetEP4CPed", "_ZTV22CTaskSimpleGangDriveBy", 0}, // CTaskSimpleGangDriveBy::PlayerTarget(CPed*)
    {"_ZN20CTaskComplexEnterCar25PreparePedForVehicleEnterEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::PreparePedForVehicleEnter(CPed*)
    {"_ZN31CTaskComplexCarSlowBeDraggedOut24PreparePedForVehicleExitEP4CPed", "_ZTV31CTaskComplexCarSlowBeDraggedOut", 0}, // CTaskComplexCarSlowBeDraggedOut::PreparePedForVehicleExit(CPed*)
    {"_ZN20CTaskComplexLeaveCar24PreparePedForVehicleExitEP4CPed", "_ZTV20CTaskComplexLeaveCar", 0}, // CTaskComplexLeaveCar::PreparePedForVehicleExit(CPed*)
    {"_ZN20CTaskComplexEnterCar25PrepareVehicleForPedEnterEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::PrepareVehicleForPedEnter(CPed*)
    {"_ZN31CTaskComplexCarSlowBeDraggedOut24PrepareVehicleForPedExitEP4CPed", "_ZTV31CTaskComplexCarSlowBeDraggedOut", 0}, // CTaskComplexCarSlowBeDraggedOut::PrepareVehicleForPedExit(CPed*)
    {"_ZN20CTaskComplexLeaveCar24PrepareVehicleForPedExitEP4CPed", "_ZTV20CTaskComplexLeaveCar", 0}, // CTaskComplexLeaveCar::PrepareVehicleForPedExit(CPed*)
    {"_ZN18CTaskSimpleJetPack12ProcessAnimsEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::ProcessAnims(CPed*)
    {"_ZN18CTaskSimpleJetPack16ProcessControlAIEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::ProcessControlAI(CPed*)
    {"_ZN15CTaskSimpleSwim16ProcessControlAIEP4CPed", "_ZTV15CTaskSimpleSwim", 0}, // CTaskSimpleSwim::ProcessControlAI(CPed*)
    {"_ZN15CTaskSimpleSwim14ProcessEffectsEP4CPed", "_ZTV15CTaskSimpleSwim", 0}, // CTaskSimpleSwim::ProcessEffects(CPed*)
    {"_ZN15CTaskSimpleFall11ProcessFallEP4CPed", "_ZTV15CTaskSimpleFall", 0}, // CTaskSimpleFall::ProcessFall(CPed*)
    {"_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed", "_ZTV15CTaskSimpleSwim", 0}, // CTaskSimpleSwim::ProcessSwimAnims(CPed*)
    {"_ZN15CTaskSimpleSwim25ProcessSwimmingResistanceEP4CPed", "_ZTV15CTaskSimpleSwim", 0}, // CTaskSimpleSwim::ProcessSwimmingResistance(CPed*)
    {"_ZN18CTaskSimpleJetPack13ProcessThrustEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::ProcessThrust(CPed*)
    {"_ZN23CTaskComplexAvoidEntity6QuitIKEP4CPed", "_ZTV23CTaskComplexAvoidEntity", 0}, // CTaskComplexAvoidEntity::QuitIK(CPed*)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering6QuitIKEP4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", 0}, // CTaskComplexAvoidOtherPedWhileWandering::QuitIK(CPed*)
    {"_ZN25CTaskSimpleAchieveHeading6QuitIKEP4CPed", "_ZTV25CTaskSimpleAchieveHeading", 0}, // CTaskSimpleAchieveHeading::QuitIK(CPed*)
    {"_ZN15CTaskSimpleGoTo6QuitIKEP4CPed", "_ZTV15CTaskSimpleGoTo", 0}, // CTaskSimpleGoTo::QuitIK(CPed*)
    {"_ZN27CPlayerRelationshipRecorder28RecordRelationshipWithPlayerEPK4CPed", "_ZTV27CPlayerRelationshipRecorder", 0}, // CPlayerRelationshipRecorder::RecordRelationshipWithPlayer(CPed const*)
    {"_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed", "_ZTV11CCoverPoint", 0}, // CCoverPoint::ReleaseCoverPointForPed(CPed*)
    {"_ZN26CTaskComplexUseMobilePhone16RemovePhoneModelEP4CPed", "_ZTV26CTaskComplexUseMobilePhone", 0}, // CTaskComplexUseMobilePhone::RemovePhoneModel(CPed*)
    {"_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed", "_ZTV18CTaskSimpleJetPack", 0}, // CTaskSimpleJetPack::RenderJetPack(CPed*)
    {"_ZN11CCoverPoint23ReserveCoverPointForPedEP4CPed", "_ZTV11CCoverPoint", 0}, // CCoverPoint::ReserveCoverPointForPed(CPed*)
    {"_ZN15CTaskSimpleDuck11RestartTaskEP4CPed", "_ZTV15CTaskSimpleDuck", 0}, // CTaskSimpleDuck::RestartTask(CPed*)
    {"_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed", "_ZTV18CTaskSimpleGiveCPR", 0}, // CTaskSimpleGiveCPR::ReviveDeadPed(CPed*) const
    {"_ZNK15CTaskComplexDie14SayDeathSampleEP4CPed", "_ZTV15CTaskComplexDie", 0}, // CTaskComplexDie::SayDeathSample(CPed*) const
    {"_ZN18CTaskComplexWander19ScanForBlockedNodesEP4CPed", "_ZTV18CTaskComplexWander", 0}, // CTaskComplexWander::ScanForBlockedNodes(CPed*)
    {"_ZN26CTaskComplexWanderStandard14ScanForEffectsEP4CPed", "_ZTV26CTaskComplexWanderStandard", 0}, // CTaskComplexWanderStandard::ScanForEffects(CPed*)
    {"_ZN22CTaskComplexGangLeader12ScanForStuffEP4CPed", "_ZTV22CTaskComplexGangLeader", 0}, // CTaskComplexGangLeader::ScanForStuff(CPed*)
    {"_ZN21CTaskComplexWanderCop12ScanForStuffEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::ScanForStuff(CPed*)
    {"_ZN26CTaskComplexWanderCriminal12ScanForStuffEP4CPed", "_ZTV26CTaskComplexWanderCriminal", 0}, // CTaskComplexWanderCriminal::ScanForStuff(CPed*)
    {"_ZN22CTaskComplexWanderFlee12ScanForStuffEP4CPed", "_ZTV22CTaskComplexWanderFlee", 0}, // CTaskComplexWanderFlee::ScanForStuff(CPed*)
    {"_ZN22CTaskComplexWanderGang12ScanForStuffEP4CPed", "_ZTV22CTaskComplexWanderGang", 0}, // CTaskComplexWanderGang::ScanForStuff(CPed*)
    {"_ZN23CTaskComplexWanderMedic12ScanForStuffEP4CPed", "_ZTV23CTaskComplexWanderMedic", 0}, // CTaskComplexWanderMedic::ScanForStuff(CPed*)
    {"_ZN28CTaskComplexWanderProstitute12ScanForStuffEP4CPed", "_ZTV28CTaskComplexWanderProstitute", 0}, // CTaskComplexWanderProstitute::ScanForStuff(CPed*)
    {"_ZN26CTaskComplexWanderStandard12ScanForStuffEP4CPed", "_ZTV26CTaskComplexWanderStandard", 0}, // CTaskComplexWanderStandard::ScanForStuff(CPed*)
    {"_ZN21CTaskInteriorBeInShop12ScanForStuffEP4CPed", "_ZTV21CTaskInteriorBeInShop", 0}, // CTaskInteriorBeInShop::ScanForStuff(CPed*)
    {"_ZN30CTaskComplexUsePairedAttractor15SeekPartnershipEP4CPed", "_ZTV30CTaskComplexUsePairedAttractor", 0}, // CTaskComplexUsePairedAttractor::SeekPartnership(CPed*)
    {"_ZN24CTaskSimpleGoToPointFine18SetBlendedMoveAnimEP4CPed", "_ZTV24CTaskSimpleGoToPointFine", 0}, // CTaskSimpleGoToPointFine::SetBlendedMoveAnim(CPed*)
    {"_ZNK26CTaskComplexSmartFleePoint23SetDefaultTaskWanderDirEP4CPed", "_ZTV26CTaskComplexSmartFleePoint", 0}, // CTaskComplexSmartFleePoint::SetDefaultTaskWanderDir(CPed*) const
    {"_ZN15CTaskSimpleDuck11SetMoveAnimEP4CPed", "_ZTV15CTaskSimpleDuck", 0}, // CTaskSimpleDuck::SetMoveAnim(CPed*)
    {"_ZN17CTaskSimpleUseGun11SetMoveAnimEP4CPed", "_ZTV17CTaskSimpleUseGun", 0}, // CTaskSimpleUseGun::SetMoveAnim(CPed*)
    {"_ZN26CTaskComplexWanderStandard18SetNextMinScanTimeEP4CPed", "_ZTV26CTaskComplexWanderStandard", 0}, // CTaskComplexWanderStandard::SetNextMinScanTime(CPed*)
    {"_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed", "_ZTV35CTaskComplexLeaveCarAsPassengerWait", 0}, // CTaskComplexLeaveCarAsPassengerWait::SetPedInZerothPassengerSeat(CPed*) const
    {"_ZN25CTaskComplexPolicePursuit10SetPursuitEP4CPed", "_ZTV25CTaskComplexPolicePursuit", 0}, // CTaskComplexPolicePursuit::SetPursuit(CPed*)
    {"_ZN23CTaskComplexAvoidEntity7SetUpIKEP4CPed", "_ZTV23CTaskComplexAvoidEntity", 0}, // CTaskComplexAvoidEntity::SetUpIK(CPed*)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering7SetUpIKEP4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", 0}, // CTaskComplexAvoidOtherPedWhileWandering::SetUpIK(CPed*)
    {"_ZN25CTaskSimpleAchieveHeading7SetUpIKEP4CPed", "_ZTV25CTaskSimpleAchieveHeading", 0}, // CTaskSimpleAchieveHeading::SetUpIK(CPed*)
    {"_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed", "_ZTV15CTaskSimpleGoTo", 0}, // CTaskSimpleGoTo::SetUpIK(CPed*)
    {"_ZN20CTaskComplexEnterCar15SetVehicleFlagsEP4CPed", "_ZTV20CTaskComplexEnterCar", 0}, // CTaskComplexEnterCar::SetVehicleFlags(CPed*)
    {"_ZN25CTaskComplexPolicePursuit9SetWeaponEP4CPed", "_ZTV25CTaskComplexPolicePursuit", 0}, // CTaskComplexPolicePursuit::SetWeapon(CPed*)
    {"_ZNK21CTaskComplexWanderCop18ShouldPursuePlayerEP4CPed", "_ZTV21CTaskComplexWanderCop", 0}, // CTaskComplexWanderCop::ShouldPursuePlayer(CPed*) const
    {"_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed", "_ZTV19CTaskSimpleCarDrive", 0}, // CTaskSimpleCarDrive::StartAnimDoorCloseRolling(CPed const*)
    {"_ZN19CTaskSimpleCarDrive12StartBoppingEP4CPed", "_ZTV19CTaskSimpleCarDrive", 0}, // CTaskSimpleCarDrive::StartBopping(CPed*)
    {"_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed", "_ZTV15CTaskSimpleJump", 0}, // CTaskSimpleJump::StartLaunchAnim(CPed*)
    {"_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed", "_ZTV22CTaskInteriorSitAtDesk", 0}, // CTaskInteriorSitAtDesk::StartRandomOneOffAnim(CPed*)
    {"_ZNK16CTaskSimpleClimb11StartSpeechEP4CPed", "_ZTV16CTaskSimpleClimb", 0}, // CTaskSimpleClimb::StartSpeech(CPed*) const
    {"_ZN26CTaskComplexUseMobilePhone4StopEP4CPed", "_ZTV26CTaskComplexUseMobilePhone", 0}, // CTaskComplexUseMobilePhone::Stop(CPed*)
    {"_ZN19CTaskSimpleCarDrive9TriggerIKEP4CPed", "_ZTV19CTaskSimpleCarDrive", 0}, // CTaskSimpleCarDrive::TriggerIK(CPed*)
    {"_ZN18CTaskComplexWander9UpdateDirEPK4CPed", "_ZTV18CTaskComplexWander", 0}, // CTaskComplexWander::UpdateDir(CPed const*)
    {"_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed", "_ZTV24CTaskComplexUseEntryExit", 0}, // CTaskComplexUseEntryExit::UseEntryExit(CPed*)
    {"_ZN30CTaskComplexPlayHandSignalAnim11UseFatHandsEP4CPed", "_ZTV30CTaskComplexPlayHandSignalAnim", 0}, // CTaskComplexPlayHandSignalAnim::UseFatHands(CPed*)
};

} // namespace

DT_TEST(tasks_wave10, tasks_w10_e0,
    "_ZN21CTaskInteriorLieInBed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s0,
    "_ZN21CTaskInteriorLieInBed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p0,
    "_ZN21CTaskInteriorLieInBed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e1,
    "_ZN22CTaskInteriorSitAtDesk10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s1,
    "_ZN22CTaskInteriorSitAtDesk10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p1,
    "_ZN22CTaskInteriorSitAtDesk10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e2,
    "_ZN23CTaskInteriorSitInChair10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s2,
    "_ZN23CTaskInteriorSitInChair10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p2,
    "_ZN23CTaskInteriorSitInChair10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e3,
    "_ZN18CTaskLeanOnVehicle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s3,
    "_ZN18CTaskLeanOnVehicle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p3,
    "_ZN18CTaskLeanOnVehicle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e4,
    "_ZN25CTaskSimpleAchieveHeading10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s4,
    "_ZN25CTaskSimpleAchieveHeading10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p4,
    "_ZN25CTaskSimpleAchieveHeading10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e5,
    "_ZN35CTaskSimpleAffectSecondaryBehaviour10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s5,
    "_ZN35CTaskSimpleAffectSecondaryBehaviour10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p5,
    "_ZN35CTaskSimpleAffectSecondaryBehaviour10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e6,
    "_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s6,
    "_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p6,
    "_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e7,
    "_ZN16CTaskSimpleBeHit10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s7,
    "_ZN16CTaskSimpleBeHit10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p7,
    "_ZN16CTaskSimpleBeHit10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e8,
    "_ZN27CTaskSimpleBeHitWhileMoving10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s8,
    "_ZN27CTaskSimpleBeHitWhileMoving10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p8,
    "_ZN27CTaskSimpleBeHitWhileMoving10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e9,
    "_ZN27CTaskSimpleBeKickedOnGround10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s9,
    "_ZN27CTaskSimpleBeKickedOnGround10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p9,
    "_ZN27CTaskSimpleBeKickedOnGround10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e10,
    "_ZN21CTaskSimpleBikeJacked10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s10,
    "_ZN21CTaskSimpleBikeJacked10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p10,
    "_ZN21CTaskSimpleBikeJacked10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e11,
    "_ZN19CTaskSimpleCarAlign10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s11,
    "_ZN19CTaskSimpleCarAlign10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p11,
    "_ZN19CTaskSimpleCarAlign10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e12,
    "_ZN33CTaskSimpleCarCloseDoorFromInside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s12,
    "_ZN33CTaskSimpleCarCloseDoorFromInside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p12,
    "_ZN33CTaskSimpleCarCloseDoorFromInside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e13,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s13,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p13,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e14,
    "_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s14,
    "_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p14,
    "_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e15,
    "_ZN24CTaskSimpleCarDriveTimed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s15,
    "_ZN24CTaskSimpleCarDriveTimed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p15,
    "_ZN24CTaskSimpleCarDriveTimed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e16,
    "_ZN21CTaskSimpleCarFallOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s16,
    "_ZN21CTaskSimpleCarFallOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p16,
    "_ZN21CTaskSimpleCarFallOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e17,
    "_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s17,
    "_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p17,
    "_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e18,
    "_ZN19CTaskSimpleCarGetIn10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s18,
    "_ZN19CTaskSimpleCarGetIn10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p18,
    "_ZN19CTaskSimpleCarGetIn10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e19,
    "_ZN20CTaskSimpleCarGetOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s19,
    "_ZN20CTaskSimpleCarGetOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p19,
    "_ZN20CTaskSimpleCarGetOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e20,
    "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s20,
    "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p20,
    "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e21,
    "_ZN21CTaskSimpleCarJumpOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s21,
    "_ZN21CTaskSimpleCarJumpOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p21,
    "_ZN21CTaskSimpleCarJumpOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e22,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s22,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p22,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e23,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s23,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p23,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e24,
    "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s24,
    "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p24,
    "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e25,
    "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s25,
    "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p25,
    "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e26,
    "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s26,
    "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p26,
    "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e27,
    "_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s27,
    "_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p27,
    "_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e28,
    "_ZN27CTaskSimpleCarSetTempAction10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s28,
    "_ZN27CTaskSimpleCarSetTempAction10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p28,
    "_ZN27CTaskSimpleCarSetTempAction10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e29,
    "_ZN21CTaskSimpleCarShuffle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s29,
    "_ZN21CTaskSimpleCarShuffle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p29,
    "_ZN21CTaskSimpleCarShuffle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e30,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s30,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p30,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e31,
    "_ZN28CTaskSimpleCarSlowDragPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s31,
    "_ZN28CTaskSimpleCarSlowDragPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p31,
    "_ZN28CTaskSimpleCarSlowDragPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e32,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s32,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p32,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e33,
    "_ZN28CTaskSimpleCarWaitToSlowDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s33,
    "_ZN28CTaskSimpleCarWaitToSlowDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p33,
    "_ZN28CTaskSimpleCarWaitToSlowDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e34,
    "_ZN18CTaskSimpleChoking10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s34,
    "_ZN18CTaskSimpleChoking10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p34,
    "_ZN18CTaskSimpleChoking10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e35,
    "_ZN22CTaskSimpleClearLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s35,
    "_ZN22CTaskSimpleClearLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p35,
    "_ZN22CTaskSimpleClearLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e36,
    "_ZN16CTaskSimpleClimb10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s36,
    "_ZN16CTaskSimpleClimb10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p36,
    "_ZN16CTaskSimpleClimb10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e37,
    "_ZN28CTaskSimpleCreateCarAndGetIn10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s37,
    "_ZN28CTaskSimpleCreateCarAndGetIn10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p37,
    "_ZN28CTaskSimpleCreateCarAndGetIn10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e38,
    "_ZN15CTaskSimpleDead10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s38,
    "_ZN15CTaskSimpleDead10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p38,
    "_ZN15CTaskSimpleDead10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e39,
    "_ZN14CTaskSimpleDie10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s39,
    "_ZN14CTaskSimpleDie10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p39,
    "_ZN14CTaskSimpleDie10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e40,
    "_ZN19CTaskSimpleDieInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s40,
    "_ZN19CTaskSimpleDieInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p40,
    "_ZN19CTaskSimpleDieInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e41,
    "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s41,
    "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p41,
    "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e42,
    "_ZN16CTaskSimpleDrown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s42,
    "_ZN16CTaskSimpleDrown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p42,
    "_ZN16CTaskSimpleDrown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e43,
    "_ZN21CTaskSimpleDrownInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s43,
    "_ZN21CTaskSimpleDrownInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p43,
    "_ZN21CTaskSimpleDrownInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e44,
    "_ZN15CTaskSimpleDuck10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s44,
    "_ZN15CTaskSimpleDuck10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p44,
    "_ZN15CTaskSimpleDuck10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e45,
    "_ZN21CTaskSimpleDuckToggle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s45,
    "_ZN21CTaskSimpleDuckToggle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p45,
    "_ZN21CTaskSimpleDuckToggle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e46,
    "_ZN33CTaskSimpleDuckWhileShotsWhizzing10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s46,
    "_ZN33CTaskSimpleDuckWhileShotsWhizzing10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p46,
    "_ZN33CTaskSimpleDuckWhileShotsWhizzing10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e47,
    "_ZN22CTaskSimpleEvasiveDive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s47,
    "_ZN22CTaskSimpleEvasiveDive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p47,
    "_ZN22CTaskSimpleEvasiveDive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e48,
    "_ZN22CTaskSimpleEvasiveStep10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s48,
    "_ZN22CTaskSimpleEvasiveStep10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p48,
    "_ZN22CTaskSimpleEvasiveStep10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e49,
    "_ZN17CTaskSimpleFacial10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s49,
    "_ZN17CTaskSimpleFacial10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p49,
    "_ZN17CTaskSimpleFacial10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e50,
    "_ZN15CTaskSimpleFall10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s50,
    "_ZN15CTaskSimpleFall10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p50,
    "_ZN15CTaskSimpleFall10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e51,
    "_ZN16CTaskSimpleFight10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s51,
    "_ZN16CTaskSimpleFight10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p51,
    "_ZN16CTaskSimpleFight10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e52,
    "_ZN26CTaskSimpleFightingControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s52,
    "_ZN26CTaskSimpleFightingControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p52,
    "_ZN26CTaskSimpleFightingControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e53,
    "_ZN22CTaskSimpleGangDriveBy10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s53,
    "_ZN22CTaskSimpleGangDriveBy10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p53,
    "_ZN22CTaskSimpleGangDriveBy10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e54,
    "_ZN16CTaskSimpleGetUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s54,
    "_ZN16CTaskSimpleGetUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p54,
    "_ZN16CTaskSimpleGetUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e55,
    "_ZN18CTaskSimpleGiveCPR10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s55,
    "_ZN18CTaskSimpleGiveCPR10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p55,
    "_ZN18CTaskSimpleGiveCPR10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e56,
    "_ZN20CTaskSimpleGoToPoint10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s56,
    "_ZN20CTaskSimpleGoToPoint10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p56,
    "_ZN20CTaskSimpleGoToPoint10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e57,
    "_ZN24CTaskSimpleGoToPointFine10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s57,
    "_ZN24CTaskSimpleGoToPointFine10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p57,
    "_ZN24CTaskSimpleGoToPointFine10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e58,
    "_ZN21CTaskSimpleGunControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s58,
    "_ZN21CTaskSimpleGunControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p58,
    "_ZN21CTaskSimpleGunControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e59,
    "_ZN18CTaskSimpleHitHead10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s59,
    "_ZN18CTaskSimpleHitHead10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p59,
    "_ZN18CTaskSimpleHitHead10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e60,
    "_ZN21CTaskSimpleHoldEntity10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s60,
    "_ZN21CTaskSimpleHoldEntity10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p60,
    "_ZN21CTaskSimpleHoldEntity10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e61,
    "_ZN25CTaskSimpleHurtPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s61,
    "_ZN25CTaskSimpleHurtPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p61,
    "_ZN25CTaskSimpleHurtPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e62,
    "_ZN18CTaskSimpleIKChain10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s62,
    "_ZN18CTaskSimpleIKChain10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p62,
    "_ZN18CTaskSimpleIKChain10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e63,
    "_ZN20CTaskSimpleIKManager10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s63,
    "_ZN20CTaskSimpleIKManager10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p63,
    "_ZN20CTaskSimpleIKManager10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e64,
    "_ZN16CTaskSimpleInAir10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[64], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s64,
    "_ZN16CTaskSimpleInAir10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[64], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p64,
    "_ZN16CTaskSimpleInAir10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[64], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e65,
    "_ZN18CTaskSimpleJetPack10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s65,
    "_ZN18CTaskSimpleJetPack10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p65,
    "_ZN18CTaskSimpleJetPack10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e66,
    "_ZN15CTaskSimpleJump10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s66,
    "_ZN15CTaskSimpleJump10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p66,
    "_ZN15CTaskSimpleJump10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e67,
    "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[67], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s67,
    "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[67], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p67,
    "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[67], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e68,
    "_ZN15CTaskSimpleLand10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s68,
    "_ZN15CTaskSimpleLand10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p68,
    "_ZN15CTaskSimpleLand10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e69,
    "_ZN22CTaskSimpleOnEscalator10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[69], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s69,
    "_ZN22CTaskSimpleOnEscalator10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[69], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p69,
    "_ZN22CTaskSimpleOnEscalator10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[69], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e70,
    "_ZN21CTaskSimplePickUpBike10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[70], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s70,
    "_ZN21CTaskSimplePickUpBike10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[70], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p70,
    "_ZN21CTaskSimplePickUpBike10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[70], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e71,
    "_ZN29CTaskSimplePlayHandSignalAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s71,
    "_ZN29CTaskSimplePlayHandSignalAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p71,
    "_ZN29CTaskSimplePlayHandSignalAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e72,
    "_ZN23CTaskSimplePlayerOnFire10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s72,
    "_ZN23CTaskSimplePlayerOnFire10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p72,
    "_ZN23CTaskSimplePlayerOnFire10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e73,
    "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s73,
    "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p73,
    "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e74,
    "_ZN18CTaskSimpleRunAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s74,
    "_ZN18CTaskSimpleRunAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p74,
    "_ZN18CTaskSimpleRunAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e75,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[75], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s75,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[75], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p75,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[75], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e76,
    "_ZN23CTaskSimpleRunNamedAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[76], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s76,
    "_ZN23CTaskSimpleRunNamedAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[76], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p76,
    "_ZN23CTaskSimpleRunNamedAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[76], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e77,
    "_ZN23CTaskSimpleRunTimedAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[77], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s77,
    "_ZN23CTaskSimpleRunTimedAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[77], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p77,
    "_ZN23CTaskSimpleRunTimedAnim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[77], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e78,
    "_ZN14CTaskSimpleSay10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s78,
    "_ZN14CTaskSimpleSay10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p78,
    "_ZN14CTaskSimpleSay10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e79,
    "_ZN31CTaskSimpleSetCharDecisionMaker10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[79], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s79,
    "_ZN31CTaskSimpleSetCharDecisionMaker10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[79], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p79,
    "_ZN31CTaskSimpleSetCharDecisionMaker10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[79], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e80,
    "_ZN29CTaskSimpleSetPedAsAutoDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[80], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s80,
    "_ZN29CTaskSimpleSetPedAsAutoDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[80], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p80,
    "_ZN29CTaskSimpleSetPedAsAutoDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[80], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e81,
    "_ZN20CTaskSimpleShakeFist10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s81,
    "_ZN20CTaskSimpleShakeFist10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p81,
    "_ZN20CTaskSimpleShakeFist10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e82,
    "_ZN18CTaskSimpleSitDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[82], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s82,
    "_ZN18CTaskSimpleSitDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[82], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p82,
    "_ZN18CTaskSimpleSitDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[82], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e83,
    "_ZN18CTaskSimpleSitIdle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[83], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s83,
    "_ZN18CTaskSimpleSitIdle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[83], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p83,
    "_ZN18CTaskSimpleSitIdle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[83], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e84,
    "_ZN23CTaskSimpleSlideToCoord10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[84], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s84,
    "_ZN23CTaskSimpleSlideToCoord10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[84], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p84,
    "_ZN23CTaskSimpleSlideToCoord10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[84], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e85,
    "_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s85,
    "_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p85,
    "_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e86,
    "_ZN18CTaskSimpleStandUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[86], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s86,
    "_ZN18CTaskSimpleStandUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[86], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p86,
    "_ZN18CTaskSimpleStandUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[86], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e87,
    "_ZN22CTaskSimpleStealthKill10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s87,
    "_ZN22CTaskSimpleStealthKill10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p87,
    "_ZN22CTaskSimpleStealthKill10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e88,
    "_ZN15CTaskSimpleSwim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s88,
    "_ZN15CTaskSimpleSwim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p88,
    "_ZN15CTaskSimpleSwim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e89,
    "_ZN23CTaskSimpleThrowControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s89,
    "_ZN23CTaskSimpleThrowControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p89,
    "_ZN23CTaskSimpleThrowControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e90,
    "_ZN26CTaskSimpleThrowProjectile10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s90,
    "_ZN26CTaskSimpleThrowProjectile10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p90,
    "_ZN26CTaskSimpleThrowProjectile10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e91,
    "_ZN16CTaskSimpleTired10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s91,
    "_ZN16CTaskSimpleTired10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p91,
    "_ZN16CTaskSimpleTired10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e92,
    "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s92,
    "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p92,
    "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e93,
    "_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s93,
    "_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p93,
    "_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e94,
    "_ZN18CTaskSimpleTurn18010ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s94,
    "_ZN18CTaskSimpleTurn18010ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p94,
    "_ZN18CTaskSimpleTurn18010ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e95,
    "_ZN17CTaskSimpleUseGun10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s95,
    "_ZN17CTaskSimpleUseGun10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p95,
    "_ZN17CTaskSimpleUseGun10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e96,
    "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s96,
    "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p96,
    "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e97,
    "_ZN30CTaskSimpleWaitUntilPedIsInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s97,
    "_ZN30CTaskSimpleWaitUntilPedIsInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p97,
    "_ZN30CTaskSimpleWaitUntilPedIsInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e98,
    "_ZN31CTaskSimpleWaitUntilPedIsOutCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s98,
    "_ZN31CTaskSimpleWaitUntilPedIsOutCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p98,
    "_ZN31CTaskSimpleWaitUntilPedIsOutCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e99,
    "_ZN23CTaskComplexAvoidEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s99,
    "_ZN23CTaskComplexAvoidEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p99,
    "_ZN23CTaskComplexAvoidEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e100,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s100,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p100,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e101,
    "_ZN22CTaskComplexBeInCouple13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s101,
    "_ZN22CTaskComplexBeInCouple13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p101,
    "_ZN22CTaskComplexBeInCouple13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e102,
    "_ZN21CTaskComplexBeInGroup13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s102,
    "_ZN21CTaskComplexBeInGroup13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p102,
    "_ZN21CTaskComplexBeInGroup13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e103,
    "_ZN31CTaskComplexCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s103,
    "_ZN31CTaskComplexCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p103,
    "_ZN31CTaskComplexCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e104,
    "_ZN20CTaskComplexCopInCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s104,
    "_ZN20CTaskComplexCopInCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p104,
    "_ZN20CTaskComplexCopInCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e105,
    "_ZN27CTaskComplexDestroyCarMelee13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s105,
    "_ZN27CTaskComplexDestroyCarMelee13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p105,
    "_ZN27CTaskComplexDestroyCarMelee13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e106,
    "_ZN20CTaskComplexEnterCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s106,
    "_ZN20CTaskComplexEnterCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p106,
    "_ZN20CTaskComplexEnterCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e107,
    "_ZN33CTaskComplexEnterCarAsDriverTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s107,
    "_ZN33CTaskComplexEnterCarAsDriverTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p107,
    "_ZN33CTaskComplexEnterCarAsDriverTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e108,
    "_ZN36CTaskComplexEnterCarAsPassengerTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s108,
    "_ZN36CTaskComplexEnterCarAsPassengerTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p108,
    "_ZN36CTaskComplexEnterCarAsPassengerTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e109,
    "_ZN31CTaskComplexEvasiveDiveAndGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s109,
    "_ZN31CTaskComplexEvasiveDiveAndGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p109,
    "_ZN31CTaskComplexEvasiveDiveAndGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e110,
    "_ZN23CTaskComplexFallToDeath13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s110,
    "_ZN23CTaskComplexFallToDeath13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p110,
    "_ZN23CTaskComplexFallToDeath13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e111,
    "_ZN24CTaskComplexFleeShooting13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s111,
    "_ZN24CTaskComplexFleeShooting13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p111,
    "_ZN24CTaskComplexFleeShooting13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e112,
    "_ZN27CTaskComplexFollowNodeRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s112,
    "_ZN27CTaskComplexFollowNodeRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p112,
    "_ZN27CTaskComplexFollowNodeRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e113,
    "_ZN29CTaskComplexFollowPatrolRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s113,
    "_ZN29CTaskComplexFollowPatrolRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p113,
    "_ZN29CTaskComplexFollowPatrolRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e114,
    "_ZN28CTaskComplexFollowPointRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s114,
    "_ZN28CTaskComplexFollowPointRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p114,
    "_ZN28CTaskComplexFollowPointRoute13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e115,
    "_ZN39CTaskComplexGoToPointAndStandStillTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s115,
    "_ZN39CTaskComplexGoToPointAndStandStillTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p115,
    "_ZN39CTaskComplexGoToPointAndStandStillTimed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e116,
    "_ZN48CTaskComplexGoToPointUntilCollisionAndStandStill13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s116,
    "_ZN48CTaskComplexGoToPointUntilCollisionAndStandStill13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p116,
    "_ZN48CTaskComplexGoToPointUntilCollisionAndStandStill13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e117,
    "_ZN24CTaskComplexKillCriminal13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s117,
    "_ZN24CTaskComplexKillCriminal13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p117,
    "_ZN24CTaskComplexKillCriminal13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e118,
    "_ZN25CTaskComplexKillPedOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s118,
    "_ZN25CTaskComplexKillPedOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p118,
    "_ZN25CTaskComplexKillPedOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e119,
    "_ZN20CTaskComplexLeaveCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s119,
    "_ZN20CTaskComplexLeaveCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p119,
    "_ZN20CTaskComplexLeaveCar13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e120,
    "_ZN23CTaskComplexPartnerChat13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s120,
    "_ZN23CTaskComplexPartnerChat13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p120,
    "_ZN23CTaskComplexPartnerChat13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e121,
    "_ZN22CTaskComplexPassObject13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s121,
    "_ZN22CTaskComplexPassObject13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p121,
    "_ZN22CTaskComplexPassObject13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e122,
    "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s122,
    "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p122,
    "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e123,
    "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s123,
    "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p123,
    "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e124,
    "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s124,
    "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p124,
    "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e125,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s125,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p125,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e126,
    "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s126,
    "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p126,
    "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e127,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s127,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p127,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e128,
    "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s128,
    "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p128,
    "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e129,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s129,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p129,
    "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e130,
    "_ZN21CTaskComplexUseEffect13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s130,
    "_ZN21CTaskComplexUseEffect13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p130,
    "_ZN21CTaskComplexUseEffect13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e131,
    "_ZN26CTaskComplexUseMobilePhone13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s131,
    "_ZN26CTaskComplexUseMobilePhone13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p131,
    "_ZN26CTaskComplexUseMobilePhone13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e132,
    "_ZN23CTaskComplexUseSequence13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s132,
    "_ZN23CTaskComplexUseSequence13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p132,
    "_ZN23CTaskComplexUseSequence13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e133,
    "_ZN23CTaskComplexUseSwatRope13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s133,
    "_ZN23CTaskComplexUseSwatRope13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p133,
    "_ZN23CTaskComplexUseSwatRope13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e134,
    "_ZN23CTaskGoToVehicleAndLean13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s134,
    "_ZN23CTaskGoToVehicleAndLean13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p134,
    "_ZN23CTaskGoToVehicleAndLean13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e135,
    "_ZN23CTaskInteriorSitInChair13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s135,
    "_ZN23CTaskInteriorSitInChair13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p135,
    "_ZN23CTaskInteriorSitInChair13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e136,
    "_ZN25CTaskSimpleAchieveHeading13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s136,
    "_ZN25CTaskSimpleAchieveHeading13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p136,
    "_ZN25CTaskSimpleAchieveHeading13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e137,
    "_ZN20CTaskSimpleArrestPed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s137,
    "_ZN20CTaskSimpleArrestPed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p137,
    "_ZN20CTaskSimpleArrestPed13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e138,
    "_ZN33CTaskSimpleCarCloseDoorFromInside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s138,
    "_ZN33CTaskSimpleCarCloseDoorFromInside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p138,
    "_ZN33CTaskSimpleCarCloseDoorFromInside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e139,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s139,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p139,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e140,
    "_ZN19CTaskSimpleCarDrive13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s140,
    "_ZN19CTaskSimpleCarDrive13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p140,
    "_ZN19CTaskSimpleCarDrive13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e141,
    "_ZN21CTaskSimpleCarFallOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s141,
    "_ZN21CTaskSimpleCarFallOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p141,
    "_ZN21CTaskSimpleCarFallOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e142,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s142,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p142,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e143,
    "_ZN27CTaskSimpleCarSetTempAction13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s143,
    "_ZN27CTaskSimpleCarSetTempAction13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p143,
    "_ZN27CTaskSimpleCarSetTempAction13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e144,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s144,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p144,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e145,
    "_ZN28CTaskSimpleCarSlowDragPedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s145,
    "_ZN28CTaskSimpleCarSlowDragPedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p145,
    "_ZN28CTaskSimpleCarSlowDragPedOut13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e146,
    "_ZN14CTaskSimpleDie13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s146,
    "_ZN14CTaskSimpleDie13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p146,
    "_ZN14CTaskSimpleDie13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e147,
    "_ZN15CTaskSimpleDuck13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s147,
    "_ZN15CTaskSimpleDuck13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p147,
    "_ZN15CTaskSimpleDuck13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e148,
    "_ZN33CTaskSimpleDuckWhileShotsWhizzing13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s148,
    "_ZN33CTaskSimpleDuckWhileShotsWhizzing13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p148,
    "_ZN33CTaskSimpleDuckWhileShotsWhizzing13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e149,
    "_ZN17CTaskSimpleFacial13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s149,
    "_ZN17CTaskSimpleFacial13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p149,
    "_ZN17CTaskSimpleFacial13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e150,
    "_ZN15CTaskSimpleFall13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s150,
    "_ZN15CTaskSimpleFall13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p150,
    "_ZN15CTaskSimpleFall13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e151,
    "_ZN16CTaskSimpleFight13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s151,
    "_ZN16CTaskSimpleFight13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p151,
    "_ZN16CTaskSimpleFight13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e152,
    "_ZN26CTaskSimpleFightingControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s152,
    "_ZN26CTaskSimpleFightingControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p152,
    "_ZN26CTaskSimpleFightingControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e153,
    "_ZN22CTaskSimpleGangDriveBy13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s153,
    "_ZN22CTaskSimpleGangDriveBy13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p153,
    "_ZN22CTaskSimpleGangDriveBy13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e154,
    "_ZN16CTaskSimpleGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s154,
    "_ZN16CTaskSimpleGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p154,
    "_ZN16CTaskSimpleGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e155,
    "_ZN20CTaskSimpleGoToPoint13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s155,
    "_ZN20CTaskSimpleGoToPoint13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p155,
    "_ZN20CTaskSimpleGoToPoint13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e156,
    "_ZN24CTaskSimpleGoToPointFine13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s156,
    "_ZN24CTaskSimpleGoToPointFine13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p156,
    "_ZN24CTaskSimpleGoToPointFine13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e157,
    "_ZN21CTaskSimpleGunControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s157,
    "_ZN21CTaskSimpleGunControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p157,
    "_ZN21CTaskSimpleGunControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e158,
    "_ZN21CTaskSimpleHoldEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s158,
    "_ZN21CTaskSimpleHoldEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p158,
    "_ZN21CTaskSimpleHoldEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e159,
    "_ZN18CTaskSimpleIKChain13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s159,
    "_ZN18CTaskSimpleIKChain13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p159,
    "_ZN18CTaskSimpleIKChain13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e160,
    "_ZN20CTaskSimpleIKManager13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s160,
    "_ZN20CTaskSimpleIKManager13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p160,
    "_ZN20CTaskSimpleIKManager13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e161,
    "_ZN18CTaskSimpleJetPack13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s161,
    "_ZN18CTaskSimpleJetPack13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p161,
    "_ZN18CTaskSimpleJetPack13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e162,
    "_ZN23CTaskSimplePlayerOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s162,
    "_ZN23CTaskSimplePlayerOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p162,
    "_ZN23CTaskSimplePlayerOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e163,
    "_ZN18CTaskSimpleSitIdle13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s163,
    "_ZN18CTaskSimpleSitIdle13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p163,
    "_ZN18CTaskSimpleSitIdle13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e164,
    "_ZN15CTaskSimpleSwim13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s164,
    "_ZN15CTaskSimpleSwim13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p164,
    "_ZN15CTaskSimpleSwim13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e165,
    "_ZN23CTaskSimpleThrowControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s165,
    "_ZN23CTaskSimpleThrowControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p165,
    "_ZN23CTaskSimpleThrowControl13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e166,
    "_ZN16CTaskSimpleTired13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s166,
    "_ZN16CTaskSimpleTired13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p166,
    "_ZN16CTaskSimpleTired13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e167,
    "_ZN17CTaskSimpleUseGun13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s167,
    "_ZN17CTaskSimpleUseGun13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p167,
    "_ZN17CTaskSimpleUseGun13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e168,
    "_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s168,
    "_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p168,
    "_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e169,
    "_ZN16CTaskSimpleBeHit9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s169,
    "_ZN16CTaskSimpleBeHit9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p169,
    "_ZN16CTaskSimpleBeHit9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e170,
    "_ZN27CTaskSimpleBeHitWhileMoving9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s170,
    "_ZN27CTaskSimpleBeHitWhileMoving9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p170,
    "_ZN27CTaskSimpleBeHitWhileMoving9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e171,
    "_ZN27CTaskSimpleBeKickedOnGround9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s171,
    "_ZN27CTaskSimpleBeKickedOnGround9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p171,
    "_ZN27CTaskSimpleBeKickedOnGround9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e172,
    "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s172,
    "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p172,
    "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e173,
    "_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s173,
    "_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p173,
    "_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e174,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s174,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p174,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e175,
    "_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s175,
    "_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p175,
    "_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e176,
    "_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s176,
    "_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p176,
    "_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e177,
    "_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s177,
    "_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p177,
    "_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e178,
    "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s178,
    "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p178,
    "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e179,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s179,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p179,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e180,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s180,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p180,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e181,
    "_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s181,
    "_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p181,
    "_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e182,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s182,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p182,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e183,
    "_ZN28CTaskSimpleCarSlowDragPedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s183,
    "_ZN28CTaskSimpleCarSlowDragPedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p183,
    "_ZN28CTaskSimpleCarSlowDragPedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e184,
    "_ZN16CTaskSimpleClimb9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s184,
    "_ZN16CTaskSimpleClimb9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p184,
    "_ZN16CTaskSimpleClimb9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e185,
    "_ZN14CTaskSimpleDie9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s185,
    "_ZN14CTaskSimpleDie9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p185,
    "_ZN14CTaskSimpleDie9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e186,
    "_ZN22CTaskSimpleEvasiveDive9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s186,
    "_ZN22CTaskSimpleEvasiveDive9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p186,
    "_ZN22CTaskSimpleEvasiveDive9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e187,
    "_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s187,
    "_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p187,
    "_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e188,
    "_ZN15CTaskSimpleFall9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s188,
    "_ZN15CTaskSimpleFall9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p188,
    "_ZN15CTaskSimpleFall9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e189,
    "_ZN16CTaskSimpleGetUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s189,
    "_ZN16CTaskSimpleGetUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p189,
    "_ZN16CTaskSimpleGetUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e190,
    "_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s190,
    "_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p190,
    "_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e191,
    "_ZN18CTaskSimpleHitHead9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s191,
    "_ZN18CTaskSimpleHitHead9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p191,
    "_ZN18CTaskSimpleHitHead9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e192,
    "_ZN21CTaskSimpleHoldEntity9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s192,
    "_ZN21CTaskSimpleHoldEntity9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p192,
    "_ZN21CTaskSimpleHoldEntity9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e193,
    "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s193,
    "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p193,
    "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e194,
    "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[194], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s194,
    "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[194], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p194,
    "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[194], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e195,
    "_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[195], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s195,
    "_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[195], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p195,
    "_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[195], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e196,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[196], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s196,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[196], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p196,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[196], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e197,
    "_ZN23CTaskSimpleRunNamedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[197], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s197,
    "_ZN23CTaskSimpleRunNamedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[197], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p197,
    "_ZN23CTaskSimpleRunNamedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[197], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e198,
    "_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[198], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s198,
    "_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[198], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p198,
    "_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[198], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e199,
    "_ZN20CTaskSimpleShakeFist9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[199], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s199,
    "_ZN20CTaskSimpleShakeFist9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[199], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p199,
    "_ZN20CTaskSimpleShakeFist9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[199], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e200,
    "_ZN18CTaskSimpleSitDown9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s200,
    "_ZN18CTaskSimpleSitDown9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p200,
    "_ZN18CTaskSimpleSitDown9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e201,
    "_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s201,
    "_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p201,
    "_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e202,
    "_ZN18CTaskSimpleStandUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s202,
    "_ZN18CTaskSimpleStandUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p202,
    "_ZN18CTaskSimpleStandUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e203,
    "_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s203,
    "_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p203,
    "_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e204,
    "_ZN16CTaskSimpleTired9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s204,
    "_ZN16CTaskSimpleTired9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p204,
    "_ZN16CTaskSimpleTired9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e205,
    "_ZN18CTaskSimpleTurn1809StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[205], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s205,
    "_ZN18CTaskSimpleTurn1809StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[205], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p205,
    "_ZN18CTaskSimpleTurn1809StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[205], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e206,
    "_ZN17CTaskSimpleUseGun9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s206,
    "_ZN17CTaskSimpleUseGun9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p206,
    "_ZN17CTaskSimpleUseGun9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e207,
    "_ZN21CTaskSimpleBikeJacked14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[207], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s207,
    "_ZN21CTaskSimpleBikeJacked14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[207], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p207,
    "_ZN21CTaskSimpleBikeJacked14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[207], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e208,
    "_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[208], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s208,
    "_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[208], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p208,
    "_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[208], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e209,
    "_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s209,
    "_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p209,
    "_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e210,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[210], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s210,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[210], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p210,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[210], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e211,
    "_ZN19CTaskSimpleCarDrive14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[211], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s211,
    "_ZN19CTaskSimpleCarDrive14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[211], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p211,
    "_ZN19CTaskSimpleCarDrive14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[211], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e212,
    "_ZN21CTaskSimpleCarFallOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[212], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s212,
    "_ZN21CTaskSimpleCarFallOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[212], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p212,
    "_ZN21CTaskSimpleCarFallOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[212], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e213,
    "_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[213], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s213,
    "_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[213], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p213,
    "_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[213], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e214,
    "_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s214,
    "_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p214,
    "_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e215,
    "_ZN21CTaskSimpleCarJumpOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[215], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s215,
    "_ZN21CTaskSimpleCarJumpOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[215], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p215,
    "_ZN21CTaskSimpleCarJumpOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[215], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e216,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s216,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p216,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e217,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[217], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s217,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[217], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p217,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[217], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e218,
    "_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[218], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s218,
    "_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[218], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p218,
    "_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[218], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e219,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s219,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p219,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e220,
    "_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[220], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s220,
    "_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[220], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p220,
    "_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[220], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e221,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s221,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p221,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e222,
    "_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s222,
    "_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p222,
    "_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e223,
    "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s223,
    "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p223,
    "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e224,
    "_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s224,
    "_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p224,
    "_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e225,
    "_ZN17CTaskSimpleUseGun14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s225,
    "_ZN17CTaskSimpleUseGun14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p225,
    "_ZN17CTaskSimpleUseGun14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e226,
    "_ZN22CTaskComplexBeInCouple10AbortArmIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s226,
    "_ZN22CTaskComplexBeInCouple10AbortArmIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p226,
    "_ZN22CTaskComplexBeInCouple10AbortArmIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e227,
    "_ZN15CTaskSimpleDuck23AbortBecauseOfOtherDuckEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s227,
    "_ZN15CTaskSimpleDuck23AbortBecauseOfOtherDuckEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p227,
    "_ZN15CTaskSimpleDuck23AbortBecauseOfOtherDuckEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e228,
    "_ZN25CTaskComplexKillPedOnFoot7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s228,
    "_ZN25CTaskComplexKillPedOnFoot7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p228,
    "_ZN25CTaskComplexKillPedOnFoot7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e229,
    "_ZN22CTaskComplexPassObject7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s229,
    "_ZN22CTaskComplexPassObject7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p229,
    "_ZN22CTaskComplexPassObject7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e230,
    "_ZN19CTaskSimpleCarDrive7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s230,
    "_ZN19CTaskSimpleCarDrive7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p230,
    "_ZN19CTaskSimpleCarDrive7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e231,
    "_ZN17CTaskSimpleUseGun7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s231,
    "_ZN17CTaskSimpleUseGun7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p231,
    "_ZN17CTaskSimpleUseGun7AbortIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e232,
    "_ZN23CTaskComplexUseSwatRope13AbortUrgentlyEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s232,
    "_ZN23CTaskComplexUseSwatRope13AbortUrgentlyEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p232,
    "_ZN23CTaskComplexUseSwatRope13AbortUrgentlyEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e233,
    "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s233,
    "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p233,
    "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e234,
    "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s234,
    "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p234,
    "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e235,
    "_ZN16CTaskSimpleInAir17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s235,
    "_ZN16CTaskSimpleInAir17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p235,
    "_ZN16CTaskSimpleInAir17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e236,
    "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s236,
    "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p236,
    "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e237,
    "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s237,
    "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p237,
    "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e238,
    "_ZN26CTaskSimpleFightingControl15CalcMoveCommandEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s238,
    "_ZN26CTaskSimpleFightingControl15CalcMoveCommandEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p238,
    "_ZN26CTaskSimpleFightingControl15CalcMoveCommandEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e239,
    "_ZN23CTaskComplexTrackEntity13CalcMoveRatioEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s239,
    "_ZN23CTaskComplexTrackEntity13CalcMoveRatioEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p239,
    "_ZN23CTaskComplexTrackEntity13CalcMoveRatioEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e240,
    "_ZN23CTaskComplexTrackEntity13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s240,
    "_ZN23CTaskComplexTrackEntity13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p240,
    "_ZN23CTaskComplexTrackEntity13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e241,
    "_ZN23CTaskGoToVehicleAndLean13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s241,
    "_ZN23CTaskGoToVehicleAndLean13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p241,
    "_ZN23CTaskGoToVehicleAndLean13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e242,
    "_ZN27CTaskComplexDestroyCarArmed32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s242,
    "_ZN27CTaskComplexDestroyCarArmed32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p242,
    "_ZN27CTaskComplexDestroyCarArmed32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e243,
    "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s243,
    "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p243,
    "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e244,
    "_ZN30CTaskComplexKillPedOnFootMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s244,
    "_ZN30CTaskComplexKillPedOnFootMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p244,
    "_ZN30CTaskComplexKillPedOnFootMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e245,
    "_ZN15CTaskSimpleDuck10CanPedDuckEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s245,
    "_ZN15CTaskSimpleDuck10CanPedDuckEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p245,
    "_ZN15CTaskSimpleDuck10CanPedDuckEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e246,
    "_ZN24CTaskComplexKillCriminal12ChangeTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s246,
    "_ZN24CTaskComplexKillCriminal12ChangeTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p246,
    "_ZN24CTaskComplexKillCriminal12ChangeTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e247,
    "_ZN16CTaskSimpleFight14ChooseAttackAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s247,
    "_ZN16CTaskSimpleFight14ChooseAttackAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p247,
    "_ZN16CTaskSimpleFight14ChooseAttackAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e248,
    "_ZN16CTaskSimpleFight18ChooseAttackPlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s248,
    "_ZN16CTaskSimpleFight18ChooseAttackPlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p248,
    "_ZN16CTaskSimpleFight18ChooseAttackPlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e249,
    "_ZN21CTaskSimpleHoldEntity19ChoosePutDownHeightEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s249,
    "_ZN21CTaskSimpleHoldEntity19ChoosePutDownHeightEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p249,
    "_ZN21CTaskSimpleHoldEntity19ChoosePutDownHeightEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e250,
    "_ZN23CScriptedBrainTaskStore5ClearEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s250,
    "_ZN23CScriptedBrainTaskStore5ClearEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p250,
    "_ZN23CScriptedBrainTaskStore5ClearEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e251,
    "_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s251,
    "_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p251,
    "_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e252,
    "_ZN25CTaskComplexPolicePursuit12ClearPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s252,
    "_ZN25CTaskComplexPolicePursuit12ClearPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p252,
    "_ZN25CTaskComplexPolicePursuit12ClearPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e253,
    "_ZNK26CTaskComplexSmartFleePoint14ComputeFleeDirEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s253,
    "_ZNK26CTaskComplexSmartFleePoint14ComputeFleeDirEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p253,
    "_ZNK26CTaskComplexSmartFleePoint14ComputeFleeDirEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e254,
    "_ZN27CTaskComplexFollowNodeRoute16ComputePathNodesEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[254], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s254,
    "_ZN27CTaskComplexFollowNodeRoute16ComputePathNodesEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[254], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p254,
    "_ZN27CTaskComplexFollowNodeRoute16ComputePathNodesEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[254], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e255,
    "_ZN24CTaskComplexWalkRoundCar12ComputeRouteEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[255], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s255,
    "_ZN24CTaskComplexWalkRoundCar12ComputeRouteEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[255], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p255,
    "_ZN24CTaskComplexWalkRoundCar12ComputeRouteEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[255], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e256,
    "_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s256,
    "_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p256,
    "_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e257,
    "_ZN24CTaskComplexWalkRoundCar23ComputeRouteRoundBigCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[257], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s257,
    "_ZN24CTaskComplexWalkRoundCar23ComputeRouteRoundBigCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[257], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p257,
    "_ZN24CTaskComplexWalkRoundCar23ComputeRouteRoundBigCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[257], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e258,
    "_ZN24CTaskComplexWalkRoundCar25ComputeRouteRoundSmallCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[258], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s258,
    "_ZN24CTaskComplexWalkRoundCar25ComputeRouteRoundSmallCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[258], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p258,
    "_ZN24CTaskComplexWalkRoundCar25ComputeRouteRoundSmallCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[258], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e259,
    "_ZN20CTaskComplexLeaveCar17ComputeTargetDoorEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[259], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s259,
    "_ZN20CTaskComplexLeaveCar17ComputeTargetDoorEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[259], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p259,
    "_ZN20CTaskComplexLeaveCar17ComputeTargetDoorEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[259], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e260,
    "_ZNK35CTaskComplexTurnToFaceEntityOrCoord20ComputeTargetHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[260], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s260,
    "_ZNK35CTaskComplexTurnToFaceEntityOrCoord20ComputeTargetHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[260], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p260,
    "_ZNK35CTaskComplexTurnToFaceEntityOrCoord20ComputeTargetHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[260], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e261,
    "_ZNK18CTaskComplexWander20ComputeTargetHeadingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s261,
    "_ZNK18CTaskComplexWander20ComputeTargetHeadingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p261,
    "_ZNK18CTaskComplexWander20ComputeTargetHeadingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e262,
    "_ZN21CTaskComplexFleePoint18ComputeTargetPointEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s262,
    "_ZN21CTaskComplexFleePoint18ComputeTargetPointEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p262,
    "_ZN21CTaskComplexFleePoint18ComputeTargetPointEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e263,
    "_ZN18CTaskSimpleIKChain13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s263,
    "_ZN18CTaskSimpleIKChain13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p263,
    "_ZN18CTaskSimpleIKChain13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e264,
    "_ZN19CTaskSimpleIKLookAt13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s264,
    "_ZN19CTaskSimpleIKLookAt13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p264,
    "_ZN19CTaskSimpleIKLookAt13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e265,
    "_ZN21CTaskSimpleIKPointArm13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s265,
    "_ZN21CTaskSimpleIKPointArm13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p265,
    "_ZN21CTaskSimpleIKPointArm13CreateIKChainEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e266,
    "_ZN20CTaskComplexEnterCar37CreateNextSubTask_AfterSimpleCarAlignEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s266,
    "_ZN20CTaskComplexEnterCar37CreateNextSubTask_AfterSimpleCarAlignEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p266,
    "_ZN20CTaskComplexEnterCar37CreateNextSubTask_AfterSimpleCarAlignEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e267,
    "_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s267,
    "_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p267,
    "_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e268,
    "_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s268,
    "_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p268,
    "_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e269,
    "_ZNK20CTaskComplexCarDrive27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s269,
    "_ZNK20CTaskComplexCarDrive27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p269,
    "_ZNK20CTaskComplexCarDrive27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e270,
    "_ZNK26CTaskComplexCarDriveWander27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s270,
    "_ZNK26CTaskComplexCarDriveWander27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p270,
    "_ZNK26CTaskComplexCarDriveWander27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e271,
    "_ZNK24CTaskComplexDriveToPoint27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s271,
    "_ZNK24CTaskComplexDriveToPoint27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p271,
    "_ZNK24CTaskComplexDriveToPoint27CreateSubTaskCannotGetInCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e272,
    "_ZN31CTaskComplexCarSlowBeDraggedOut33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s272,
    "_ZN31CTaskComplexCarSlowBeDraggedOut33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p272,
    "_ZN31CTaskComplexCarSlowBeDraggedOut33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e273,
    "_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s273,
    "_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p273,
    "_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e274,
    "_ZN20CTaskComplexLeaveCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s274,
    "_ZN20CTaskComplexLeaveCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p274,
    "_ZN20CTaskComplexLeaveCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e275,
    "_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s275,
    "_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p275,
    "_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e276,
    "_ZNK25CTaskSimpleKillPedWithCar15DamageCarBonnetEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s276,
    "_ZNK25CTaskSimpleKillPedWithCar15DamageCarBonnetEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p276,
    "_ZNK25CTaskSimpleKillPedWithCar15DamageCarBonnetEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e277,
    "_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s277,
    "_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p277,
    "_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e278,
    "_ZN23CTaskGoToVehicleAndLean8DoTidyUpEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s278,
    "_ZN23CTaskGoToVehicleAndLean8DoTidyUpEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p278,
    "_ZN23CTaskGoToVehicleAndLean8DoTidyUpEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e279,
    "_ZN20CTaskComplexCarDrive5DriveEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s279,
    "_ZN20CTaskComplexCarDrive5DriveEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p279,
    "_ZN20CTaskComplexCarDrive5DriveEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e280,
    "_ZN24CTaskComplexDriveToPoint5DriveEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s280,
    "_ZN24CTaskComplexDriveToPoint5DriveEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p280,
    "_ZN24CTaskComplexDriveToPoint5DriveEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e281,
    "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s281,
    "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p281,
    "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e282,
    "_ZN26CTaskComplexUseWaterCannon14ExtinguishFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s282,
    "_ZN26CTaskComplexUseWaterCannon14ExtinguishFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p282,
    "_ZN26CTaskComplexUseWaterCannon14ExtinguishFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e283,
    "_ZN32CTaskComplexExtinguishFireOnFoot15FindNearestFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s283,
    "_ZN32CTaskComplexExtinguishFireOnFoot15FindNearestFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p283,
    "_ZN32CTaskComplexExtinguishFireOnFoot15FindNearestFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e284,
    "_ZN16CTaskSimpleFight18FindTargetOnGroundEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s284,
    "_ZN16CTaskSimpleFight18FindTargetOnGroundEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p284,
    "_ZN16CTaskSimpleFight18FindTargetOnGroundEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e285,
    "_ZN24CTaskSimpleGoToPointFine6FinishEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s285,
    "_ZN24CTaskSimpleGoToPointFine6FinishEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p285,
    "_ZN24CTaskSimpleGoToPointFine6FinishEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e286,
    "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s286,
    "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p286,
    "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e287,
    "_ZN19CTaskSimpleCarAlign10FixHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s287,
    "_ZN19CTaskSimpleCarAlign10FixHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p287,
    "_ZN19CTaskSimpleCarAlign10FixHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e288,
    "_ZN30CTaskComplexPlayHandSignalAnim15GetAnimIdForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s288,
    "_ZN30CTaskComplexPlayHandSignalAnim15GetAnimIdForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p288,
    "_ZN30CTaskComplexPlayHandSignalAnim15GetAnimIdForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e289,
    "_ZNK36CTaskComplexSeekCoverUntilTargetDead11GetCoverPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s289,
    "_ZNK36CTaskComplexSeekCoverUntilTargetDead11GetCoverPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p289,
    "_ZNK36CTaskComplexSeekCoverUntilTargetDead11GetCoverPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e290,
    "_ZN22CTaskComplexWanderGang19GetDistanceSqToNodeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s290,
    "_ZN22CTaskComplexWanderGang19GetDistanceSqToNodeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p290,
    "_ZN22CTaskComplexWanderGang19GetDistanceSqToNodeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e291,
    "_ZN22CTaskComplexGangLeader12GetDrinkAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s291,
    "_ZN22CTaskComplexGangLeader12GetDrinkAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p291,
    "_ZN22CTaskComplexGangLeader12GetDrinkAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e292,
    "_ZN27CTaskComplexFollowNodeRoute15GetLastWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s292,
    "_ZN27CTaskComplexFollowNodeRoute15GetLastWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p292,
    "_ZN27CTaskComplexFollowNodeRoute15GetLastWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e293,
    "_ZN28CTaskComplexFollowPointRoute15GetLastWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s293,
    "_ZN28CTaskComplexFollowPointRoute15GetLastWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p293,
    "_ZN28CTaskComplexFollowPointRoute15GetLastWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e294,
    "_ZNK27CTaskComplexExtinguishFires14GetNearestFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s294,
    "_ZNK27CTaskComplexExtinguishFires14GetNearestFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p294,
    "_ZNK27CTaskComplexExtinguishFires14GetNearestFireEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e295,
    "_ZN27CTaskComplexFollowNodeRoute15GetNextWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s295,
    "_ZN27CTaskComplexFollowNodeRoute15GetNextWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p295,
    "_ZN27CTaskComplexFollowNodeRoute15GetNextWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e296,
    "_ZN28CTaskComplexFollowPointRoute15GetNextWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s296,
    "_ZN28CTaskComplexFollowPointRoute15GetNextWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p296,
    "_ZN28CTaskComplexFollowPointRoute15GetNextWaypointEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e297,
    "_ZN22CTaskComplexBeInCouple14GetPartnerSideEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s297,
    "_ZN22CTaskComplexBeInCouple14GetPartnerSideEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p297,
    "_ZN22CTaskComplexBeInCouple14GetPartnerSideEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e298,
    "_ZN22CTaskComplexGangLeader12GetSmokeAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s298,
    "_ZN22CTaskComplexGangLeader12GetSmokeAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p298,
    "_ZN22CTaskComplexGangLeader12GetSmokeAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e299,
    "_ZN16CTaskSimpleFight15GetStrikeDamageEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s299,
    "_ZN16CTaskSimpleFight15GetStrikeDamageEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p299,
    "_ZN16CTaskSimpleFight15GetStrikeDamageEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e300,
    "_ZN22CTaskGangHassleVehicle16GetTargetHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s300,
    "_ZN22CTaskGangHassleVehicle16GetTargetHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p300,
    "_ZN22CTaskGangHassleVehicle16GetTargetHeadingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e301,
    "_ZN23CScriptedBrainTaskStore7GetTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s301,
    "_ZN23CScriptedBrainTaskStore7GetTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p301,
    "_ZN23CScriptedBrainTaskStore7GetTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e302,
    "_ZN15CTaskSimpleGoTo16HasCircledTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s302,
    "_ZN15CTaskSimpleGoTo16HasCircledTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p302,
    "_ZN15CTaskSimpleGoTo16HasCircledTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e303,
    "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s303,
    "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p303,
    "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e304,
    "_ZNK25CTaskComplexHitPedWithCar11HitHurtsPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s304,
    "_ZNK25CTaskComplexHitPedWithCar11HitHurtsPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p304,
    "_ZNK25CTaskComplexHitPedWithCar11HitHurtsPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e305,
    "_ZNK25CTaskComplexHitPedWithCar11HitKillsPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s305,
    "_ZNK25CTaskComplexHitPedWithCar11HitKillsPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p305,
    "_ZNK25CTaskComplexHitPedWithCar11HitKillsPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e306,
    "_ZN19CTaskComplexPartner19IsPartnerStillValidEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s306,
    "_ZN19CTaskComplexPartner19IsPartnerStillValidEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p306,
    "_ZN19CTaskComplexPartner19IsPartnerStillValidEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e307,
    "_ZNK30CTaskComplexKillPedOnFootArmed23IsPedInLeaderFiringLineEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s307,
    "_ZNK30CTaskComplexKillPedOnFootArmed23IsPedInLeaderFiringLineEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p307,
    "_ZNK30CTaskComplexKillPedOnFootArmed23IsPedInLeaderFiringLineEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e308,
    "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s308,
    "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p308,
    "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e309,
    "_ZN15CTaskSimpleJump6LaunchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s309,
    "_ZN15CTaskSimpleJump6LaunchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p309,
    "_ZN15CTaskSimpleJump6LaunchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e310,
    "_ZN30CTaskComplexKillPedOnFootArmed25LineOfSightClearForAttackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s310,
    "_ZN30CTaskComplexKillPedOnFootArmed25LineOfSightClearForAttackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p310,
    "_ZN30CTaskComplexKillPedOnFootArmed25LineOfSightClearForAttackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e311,
    "_ZN21CTaskComplexWanderCop16LookForCarAlarmsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s311,
    "_ZN21CTaskComplexWanderCop16LookForCarAlarmsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p311,
    "_ZN21CTaskComplexWanderCop16LookForCarAlarmsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e312,
    "_ZN26CTaskComplexWanderCriminal18LookForCarsToStealEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s312,
    "_ZN26CTaskComplexWanderCriminal18LookForCarsToStealEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p312,
    "_ZN26CTaskComplexWanderCriminal18LookForCarsToStealEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e313,
    "_ZN26CTaskComplexWanderStandard19LookForChatPartnersEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s313,
    "_ZN26CTaskComplexWanderStandard19LookForChatPartnersEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p313,
    "_ZN26CTaskComplexWanderStandard19LookForChatPartnersEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e314,
    "_ZN21CTaskComplexWanderCop16LookForCriminalsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s314,
    "_ZN21CTaskComplexWanderCop16LookForCriminalsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p314,
    "_ZN21CTaskComplexWanderCop16LookForCriminalsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e315,
    "_ZN26CTaskComplexWanderStandard18LookForGangMembersEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s315,
    "_ZN26CTaskComplexWanderStandard18LookForGangMembersEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p315,
    "_ZN26CTaskComplexWanderStandard18LookForGangMembersEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e316,
    "_ZN26CTaskComplexWanderStandard15LookForSexyCarsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s316,
    "_ZN26CTaskComplexWanderStandard15LookForSexyCarsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p316,
    "_ZN26CTaskComplexWanderStandard15LookForSexyCarsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e317,
    "_ZN21CTaskComplexWanderCop20LookForStolenCopCarsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s317,
    "_ZN21CTaskComplexWanderCop20LookForStolenCopCarsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p317,
    "_ZN21CTaskComplexWanderCop20LookForStolenCopCarsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e318,
    "_ZN22CTaskSimpleGangDriveBy13LookForTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s318,
    "_ZN22CTaskSimpleGangDriveBy13LookForTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p318,
    "_ZN22CTaskSimpleGangDriveBy13LookForTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e319,
    "_ZN22CTaskSimpleGangDriveBy10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s319,
    "_ZN22CTaskSimpleGangDriveBy10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p319,
    "_ZN22CTaskSimpleGangDriveBy10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e320,
    "_ZN22CTaskSimpleStealthKill10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s320,
    "_ZN22CTaskSimpleStealthKill10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p320,
    "_ZN22CTaskSimpleStealthKill10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e321,
    "_ZN21CTaskComplexBeInGroup20MonitorMainGroupTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s321,
    "_ZN21CTaskComplexBeInGroup20MonitorMainGroupTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p321,
    "_ZN21CTaskComplexBeInGroup20MonitorMainGroupTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e322,
    "_ZN21CTaskComplexBeInGroup25MonitorSecondaryGroupTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s322,
    "_ZN21CTaskComplexBeInGroup25MonitorSecondaryGroupTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p322,
    "_ZN21CTaskComplexBeInGroup25MonitorSecondaryGroupTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e323,
    "_ZN23CTaskSimpleRunNamedAnim17OffsetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s323,
    "_ZN23CTaskSimpleRunNamedAnim17OffsetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p323,
    "_ZN23CTaskSimpleRunNamedAnim17OffsetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e324,
    "_ZN25CTaskComplexPolicePursuit14PersistPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s324,
    "_ZN25CTaskComplexPolicePursuit14PersistPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p324,
    "_ZN25CTaskComplexPolicePursuit14PersistPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e325,
    "_ZN22CTaskSimpleGangDriveBy12PlayerTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s325,
    "_ZN22CTaskSimpleGangDriveBy12PlayerTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p325,
    "_ZN22CTaskSimpleGangDriveBy12PlayerTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e326,
    "_ZN20CTaskComplexEnterCar25PreparePedForVehicleEnterEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[326], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s326,
    "_ZN20CTaskComplexEnterCar25PreparePedForVehicleEnterEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[326], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p326,
    "_ZN20CTaskComplexEnterCar25PreparePedForVehicleEnterEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[326], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e327,
    "_ZN31CTaskComplexCarSlowBeDraggedOut24PreparePedForVehicleExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s327,
    "_ZN31CTaskComplexCarSlowBeDraggedOut24PreparePedForVehicleExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p327,
    "_ZN31CTaskComplexCarSlowBeDraggedOut24PreparePedForVehicleExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e328,
    "_ZN20CTaskComplexLeaveCar24PreparePedForVehicleExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[328], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s328,
    "_ZN20CTaskComplexLeaveCar24PreparePedForVehicleExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[328], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p328,
    "_ZN20CTaskComplexLeaveCar24PreparePedForVehicleExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[328], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e329,
    "_ZN20CTaskComplexEnterCar25PrepareVehicleForPedEnterEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[329], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s329,
    "_ZN20CTaskComplexEnterCar25PrepareVehicleForPedEnterEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[329], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p329,
    "_ZN20CTaskComplexEnterCar25PrepareVehicleForPedEnterEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[329], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e330,
    "_ZN31CTaskComplexCarSlowBeDraggedOut24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s330,
    "_ZN31CTaskComplexCarSlowBeDraggedOut24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p330,
    "_ZN31CTaskComplexCarSlowBeDraggedOut24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e331,
    "_ZN20CTaskComplexLeaveCar24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s331,
    "_ZN20CTaskComplexLeaveCar24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p331,
    "_ZN20CTaskComplexLeaveCar24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e332,
    "_ZN18CTaskSimpleJetPack12ProcessAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[332], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s332,
    "_ZN18CTaskSimpleJetPack12ProcessAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[332], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p332,
    "_ZN18CTaskSimpleJetPack12ProcessAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[332], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e333,
    "_ZN18CTaskSimpleJetPack16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s333,
    "_ZN18CTaskSimpleJetPack16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p333,
    "_ZN18CTaskSimpleJetPack16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e334,
    "_ZN15CTaskSimpleSwim16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s334,
    "_ZN15CTaskSimpleSwim16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p334,
    "_ZN15CTaskSimpleSwim16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e335,
    "_ZN15CTaskSimpleSwim14ProcessEffectsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s335,
    "_ZN15CTaskSimpleSwim14ProcessEffectsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p335,
    "_ZN15CTaskSimpleSwim14ProcessEffectsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e336,
    "_ZN15CTaskSimpleFall11ProcessFallEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s336,
    "_ZN15CTaskSimpleFall11ProcessFallEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p336,
    "_ZN15CTaskSimpleFall11ProcessFallEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e337,
    "_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[337], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s337,
    "_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[337], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p337,
    "_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[337], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e338,
    "_ZN15CTaskSimpleSwim25ProcessSwimmingResistanceEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s338,
    "_ZN15CTaskSimpleSwim25ProcessSwimmingResistanceEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p338,
    "_ZN15CTaskSimpleSwim25ProcessSwimmingResistanceEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e339,
    "_ZN18CTaskSimpleJetPack13ProcessThrustEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s339,
    "_ZN18CTaskSimpleJetPack13ProcessThrustEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p339,
    "_ZN18CTaskSimpleJetPack13ProcessThrustEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e340,
    "_ZN23CTaskComplexAvoidEntity6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s340,
    "_ZN23CTaskComplexAvoidEntity6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p340,
    "_ZN23CTaskComplexAvoidEntity6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e341,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s341,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p341,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e342,
    "_ZN25CTaskSimpleAchieveHeading6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s342,
    "_ZN25CTaskSimpleAchieveHeading6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p342,
    "_ZN25CTaskSimpleAchieveHeading6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e343,
    "_ZN15CTaskSimpleGoTo6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s343,
    "_ZN15CTaskSimpleGoTo6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p343,
    "_ZN15CTaskSimpleGoTo6QuitIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e344,
    "_ZN27CPlayerRelationshipRecorder28RecordRelationshipWithPlayerEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[344], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s344,
    "_ZN27CPlayerRelationshipRecorder28RecordRelationshipWithPlayerEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[344], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p344,
    "_ZN27CPlayerRelationshipRecorder28RecordRelationshipWithPlayerEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[344], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e345,
    "_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s345,
    "_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p345,
    "_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e346,
    "_ZN26CTaskComplexUseMobilePhone16RemovePhoneModelEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s346,
    "_ZN26CTaskComplexUseMobilePhone16RemovePhoneModelEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p346,
    "_ZN26CTaskComplexUseMobilePhone16RemovePhoneModelEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e347,
    "_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[347], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s347,
    "_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[347], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p347,
    "_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[347], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e348,
    "_ZN11CCoverPoint23ReserveCoverPointForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s348,
    "_ZN11CCoverPoint23ReserveCoverPointForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p348,
    "_ZN11CCoverPoint23ReserveCoverPointForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e349,
    "_ZN15CTaskSimpleDuck11RestartTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s349,
    "_ZN15CTaskSimpleDuck11RestartTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p349,
    "_ZN15CTaskSimpleDuck11RestartTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e350,
    "_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s350,
    "_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p350,
    "_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e351,
    "_ZNK15CTaskComplexDie14SayDeathSampleEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s351,
    "_ZNK15CTaskComplexDie14SayDeathSampleEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p351,
    "_ZNK15CTaskComplexDie14SayDeathSampleEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e352,
    "_ZN18CTaskComplexWander19ScanForBlockedNodesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s352,
    "_ZN18CTaskComplexWander19ScanForBlockedNodesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p352,
    "_ZN18CTaskComplexWander19ScanForBlockedNodesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e353,
    "_ZN26CTaskComplexWanderStandard14ScanForEffectsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[353], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s353,
    "_ZN26CTaskComplexWanderStandard14ScanForEffectsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[353], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p353,
    "_ZN26CTaskComplexWanderStandard14ScanForEffectsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[353], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e354,
    "_ZN22CTaskComplexGangLeader12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s354,
    "_ZN22CTaskComplexGangLeader12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p354,
    "_ZN22CTaskComplexGangLeader12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e355,
    "_ZN21CTaskComplexWanderCop12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[355], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s355,
    "_ZN21CTaskComplexWanderCop12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[355], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p355,
    "_ZN21CTaskComplexWanderCop12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[355], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e356,
    "_ZN26CTaskComplexWanderCriminal12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s356,
    "_ZN26CTaskComplexWanderCriminal12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p356,
    "_ZN26CTaskComplexWanderCriminal12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e357,
    "_ZN22CTaskComplexWanderFlee12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s357,
    "_ZN22CTaskComplexWanderFlee12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p357,
    "_ZN22CTaskComplexWanderFlee12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e358,
    "_ZN22CTaskComplexWanderGang12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[358], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s358,
    "_ZN22CTaskComplexWanderGang12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[358], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p358,
    "_ZN22CTaskComplexWanderGang12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[358], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e359,
    "_ZN23CTaskComplexWanderMedic12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[359], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s359,
    "_ZN23CTaskComplexWanderMedic12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[359], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p359,
    "_ZN23CTaskComplexWanderMedic12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[359], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e360,
    "_ZN28CTaskComplexWanderProstitute12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[360], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s360,
    "_ZN28CTaskComplexWanderProstitute12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[360], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p360,
    "_ZN28CTaskComplexWanderProstitute12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[360], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e361,
    "_ZN26CTaskComplexWanderStandard12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s361,
    "_ZN26CTaskComplexWanderStandard12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p361,
    "_ZN26CTaskComplexWanderStandard12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e362,
    "_ZN21CTaskInteriorBeInShop12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s362,
    "_ZN21CTaskInteriorBeInShop12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p362,
    "_ZN21CTaskInteriorBeInShop12ScanForStuffEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e363,
    "_ZN30CTaskComplexUsePairedAttractor15SeekPartnershipEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s363,
    "_ZN30CTaskComplexUsePairedAttractor15SeekPartnershipEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p363,
    "_ZN30CTaskComplexUsePairedAttractor15SeekPartnershipEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e364,
    "_ZN24CTaskSimpleGoToPointFine18SetBlendedMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s364,
    "_ZN24CTaskSimpleGoToPointFine18SetBlendedMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p364,
    "_ZN24CTaskSimpleGoToPointFine18SetBlendedMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e365,
    "_ZNK26CTaskComplexSmartFleePoint23SetDefaultTaskWanderDirEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[365], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s365,
    "_ZNK26CTaskComplexSmartFleePoint23SetDefaultTaskWanderDirEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[365], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p365,
    "_ZNK26CTaskComplexSmartFleePoint23SetDefaultTaskWanderDirEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[365], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e366,
    "_ZN15CTaskSimpleDuck11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[366], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s366,
    "_ZN15CTaskSimpleDuck11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[366], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p366,
    "_ZN15CTaskSimpleDuck11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[366], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e367,
    "_ZN17CTaskSimpleUseGun11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[367], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s367,
    "_ZN17CTaskSimpleUseGun11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[367], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p367,
    "_ZN17CTaskSimpleUseGun11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[367], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e368,
    "_ZN26CTaskComplexWanderStandard18SetNextMinScanTimeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[368], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s368,
    "_ZN26CTaskComplexWanderStandard18SetNextMinScanTimeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[368], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p368,
    "_ZN26CTaskComplexWanderStandard18SetNextMinScanTimeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[368], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e369,
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s369,
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p369,
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e370,
    "_ZN25CTaskComplexPolicePursuit10SetPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s370,
    "_ZN25CTaskComplexPolicePursuit10SetPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p370,
    "_ZN25CTaskComplexPolicePursuit10SetPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e371,
    "_ZN23CTaskComplexAvoidEntity7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[371], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s371,
    "_ZN23CTaskComplexAvoidEntity7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[371], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p371,
    "_ZN23CTaskComplexAvoidEntity7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[371], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e372,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[372], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s372,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[372], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p372,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[372], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e373,
    "_ZN25CTaskSimpleAchieveHeading7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s373,
    "_ZN25CTaskSimpleAchieveHeading7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p373,
    "_ZN25CTaskSimpleAchieveHeading7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e374,
    "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[374], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s374,
    "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[374], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p374,
    "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[374], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e375,
    "_ZN20CTaskComplexEnterCar15SetVehicleFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s375,
    "_ZN20CTaskComplexEnterCar15SetVehicleFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p375,
    "_ZN20CTaskComplexEnterCar15SetVehicleFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e376,
    "_ZN25CTaskComplexPolicePursuit9SetWeaponEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s376,
    "_ZN25CTaskComplexPolicePursuit9SetWeaponEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p376,
    "_ZN25CTaskComplexPolicePursuit9SetWeaponEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e377,
    "_ZNK21CTaskComplexWanderCop18ShouldPursuePlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s377,
    "_ZNK21CTaskComplexWanderCop18ShouldPursuePlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p377,
    "_ZNK21CTaskComplexWanderCop18ShouldPursuePlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e378,
    "_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[378], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s378,
    "_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[378], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p378,
    "_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[378], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e379,
    "_ZN19CTaskSimpleCarDrive12StartBoppingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s379,
    "_ZN19CTaskSimpleCarDrive12StartBoppingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p379,
    "_ZN19CTaskSimpleCarDrive12StartBoppingEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e380,
    "_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s380,
    "_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p380,
    "_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e381,
    "_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s381,
    "_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p381,
    "_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e382,
    "_ZNK16CTaskSimpleClimb11StartSpeechEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[382], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s382,
    "_ZNK16CTaskSimpleClimb11StartSpeechEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[382], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p382,
    "_ZNK16CTaskSimpleClimb11StartSpeechEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[382], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e383,
    "_ZN26CTaskComplexUseMobilePhone4StopEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[383], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s383,
    "_ZN26CTaskComplexUseMobilePhone4StopEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[383], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p383,
    "_ZN26CTaskComplexUseMobilePhone4StopEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[383], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e384,
    "_ZN19CTaskSimpleCarDrive9TriggerIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[384], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s384,
    "_ZN19CTaskSimpleCarDrive9TriggerIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[384], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p384,
    "_ZN19CTaskSimpleCarDrive9TriggerIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[384], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e385,
    "_ZN18CTaskComplexWander9UpdateDirEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[385], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s385,
    "_ZN18CTaskComplexWander9UpdateDirEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[385], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p385,
    "_ZN18CTaskComplexWander9UpdateDirEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[385], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e386,
    "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[386], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s386,
    "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[386], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p386,
    "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[386], g, 2);
}

DT_TEST(tasks_wave10, tasks_w10_e387,
    "_ZN30CTaskComplexPlayHandSignalAnim11UseFatHandsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[387], g, 0);
}

DT_TEST(tasks_wave10, tasks_w10_s387,
    "_ZN30CTaskComplexPlayHandSignalAnim11UseFatHandsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[387], g, 1);
}

DT_TEST(tasks_wave10, tasks_w10_p387,
    "_ZN30CTaskComplexPlayHandSignalAnim11UseFatHandsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[387], g, 2);
}
