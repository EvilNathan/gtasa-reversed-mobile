// Differential A/B wave 11: Tasks remainder -- every uncovered
// Tasks symbol not taken by waves 6-10 (helpers, statics,
// allocators, cover/formation/car-enter-exit utilities, anim
// callbacks, Clone leftovers, FindPlayerPed ctors).
//
// Why this group: at HEAD 7b83436 (verified 8,424/18,265) the
// ledger has 9,224 symbols with no DT_TEST coverage.
// RenderWare (1,713) and Library/CRT (1,478) are larger but, as
// waves 8-10 documented, have no coherent isolated 300+ slice
// (TU-statics, emu/RQ GL state, libpng/OpenAL/OSWrapper
// splits). Core/Math (729), Ped (716), HUD/UI (686) and Audio
// (631) are likewise split across self types with no single
// fixture (camera/renderer/world/fire; ped/player/population;
// widget/menu/radar needing GL+texture state; audio entities
// needing device state). Tasks (342) is the largest remaining
// group sharing one self-type family and the fixture proven in
// waves 6-10. This file calls 326 of the 342.
//
// NOT covered here (16 symbols, stay `reversed`): the 9
// abstract-class D0s of size 4 (pure-virtual traps, wave 6),
// CTaskComplexPlayHandSignalAnim D0/D1/D2 (dtor reads the
// ms_modelInfoPtrs global array), CTaskComplexProstituteSolicit
// D0/D1/D2 (dtor calls FindPlayerPed(-1); the fixture player is
// index 0), and __cxx_global_array_dtor.16 (TU static, never
// claimed).
//
// Strategy: wave 10 fixture generalised -- per-side fake pools
// in every CPools global, CReferences pEmptyList,
// CWorld::Players[0] = fake ped (so the wave 7/8-excluded
// FindPlayerPed ctors and GangFollower Clone now run), seeded
// CTimer/save work buffer, rand() reseeded per side. Self is
// the wave 10 small-int-pattern object with real class vtable
// planted per side (recording fake vtable when the class has
// none, e.g. all-static utilities), m_pParent/m_pSubTask =
// recording fake subtask (so the wave 8-excluded Clone
// leftovers clone through a real vtable slot). Static/free
// entries (96, from source/game headers) get no self argument.
// Generic ABI driver: argument kinds per entry (table below,
// generated from ledger demangled signatures); integer/pointer
// args in x-registers (self first for members, 9th x-arg on
// the stack), float/CVector-by-value args as s-register lanes
// (AAPCS64 assigns the classes independently, so one prototype
// with x-args first and s-args last reproduces every signature
// here; widest is 8 explicit x-args + self, 6 s-lanes).
// Pointer args point at the fake ped/entity/subtask/event/
// intelligence/aux buffers by type (anim-callback void* = ped);
// out-refs get seeded aux slots; scalars are small (0..2, bool
// alternating) so enum/door/seat/table indices stay in domain;
// floats/vectors are position-like. Return: integer lane
// classified (null/small-int by value vs pool slot / subtask /
// self / ped / entity offset / other), float and CVector
// returns compared in s-lanes (return kind from headers);
// ctor returns are not compared (wave 7: original does not
// reliably return `this`). Self, subtask, ped, entity,
// intelligence, aux, matrix, event, clump, assoc groups, all
// pool storage/flags/freeIndex and reference nodes are
// compared with pointer lanes normalised. Cases split to
// <=8 symbols so one crash blocks <=8.
//
// Honest scope: null-pointer branches are not exercised
// (several bodies dereference without a null check, quirk
// kept); float fields of self/subtask/event are zero or
// denormal-tiny; ped/entity/group/list state beyond the
// seeded offsets is zero, so speech/weapon/streaming/cover/
// formation helpers run their empty-state gates, not live
// anim/audio/model/world state; globals defined only in the
// original (extern asm names, cover-point/task-sequence/
// melee tables) are shared between sides, so a body mutating
// one can make the second side see mutated state -- recorded
// as a failure for triage, not hidden.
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
        // Wave 11 aux seeds: out-arg slots, col sphere, node
        // address, string, ped/entity pointer lanes, empty
        // lists/group (zeroed above).
        for (int j = 0; j < 8; ++j) {
            unsigned char* slot = s.auxBuf + 0x200 + j * 0x40;
            put<float>(slot, 0, 10.0f + iter + j);
            put<float>(slot, 4, 20.0f + j);
            put<float>(slot, 8, 3.0f);
            put<int>(slot, 0x10, 1 + j);
            put<float>(slot, 0x18, 0.5f + 0.25f * j);
        }
        put<float>(s.auxBuf, 0x100, 10.0f + iter); // col sphere centre
        put<float>(s.auxBuf, 0x104, 20.0f);
        put<float>(s.auxBuf, 0x108, 3.0f);
        put<float>(s.auxBuf, 0x10C, 2.0f);         // radius
        for (int j = 0; j < 8; ++j) {
            put<void*>(s.auxBuf, 0x600 + j * 8, s.pedBuf);
            put<void*>(s.auxBuf, 0x640 + j * 8, s.entBuf);
            put<short>(s.auxBuf, 0x180 + j * 2, static_cast<short>(j));
        }
        std::memcpy(s.auxBuf + 0x700, "test", 5);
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
    const int64_t sv = static_cast<int64_t>(
        reinterpret_cast<uint64_t>(p));
    if (sv > -0x100000 && sv < 0x100000) return static_cast<long>(sv);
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

// flags: 1 = static/free (no self), 2 = ctor (return not
// compared), bits 2-3 = return kind (0 int/ptr, 1 float,
// 2 CVector). kinds: one char per explicit argument --
// p ped, e entity/vehicle, t subtask, n event, i intelligence,
// g group (zeroed aux), A anim association (aux), a aux,
// l empty list (aux), x vector ref (aux slot), y int ref
// (aux slot), z float ref (aux slot), c col sphere/triangle
// (aux), d node address (aux), r route (aux), s string,
// P ped** lane, E entity** lane, m matrix, I small int,
// B bool, F float, V CVector by value, W CVector2D by value.
struct Entry { const char* sym; const char* vtable;
               const char* kinds; int flags; };
struct Vec { float x, y, z; };
using FnI = void* (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, float, float, float,
                      float, float, float, float, float);
using FnF = float (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, float, float, float,
                      float, float, float, float, float);
using FnV = Vec (*)(void*, void*, void*, void*, void*, void*,
                    void*, void*, void*, float, float, float,
                    float, float, float, float, float);

void runEntry(dt::Ctx& c, const Entry& e, Guards& g) {
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    void* ovt = e.vtable[0] ? c.origFn(e.vtable) : nullptr;
    void* rvt = e.vtable[0] ? c.revFn(e.vtable) : nullptr;
    static const int kSmall[4] = {0, 1, 2, 1};
    for (int iter = 0; iter < 4; ++iter) {
        void* retO = nullptr;
        void* retR = nullptr;
        float fretO = 0, fretR = 0;
        Vec vretO{}, vretR{};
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
            void* xa[9] = {};
            float sa[8] = {};
            int xi = 0, si = 0;
            if (!(e.flags & 1)) xa[xi++] = s.objBuf;
            for (int j = 0; e.kinds[j]; ++j) {
                const char k = e.kinds[j];
                void* slot = s.auxBuf + 0x200 + (j & 7) * 0x40;
                switch (k) {
                case 'p': xa[xi++] = s.pedBuf; break;
                case 'e': xa[xi++] = s.entBuf; break;
                case 't': xa[xi++] = s.subBuf; break;
                case 'n': xa[xi++] = s.eventBuf; break;
                case 'i': xa[xi++] = s.intelBuf; break;
                case 'g': xa[xi++] = s.auxBuf + 0x800; break;
                case 'A': xa[xi++] = s.auxBuf; break;
                case 'a': xa[xi++] = s.auxBuf + 0x400; break;
                case 'l': xa[xi++] = s.auxBuf + 0x500; break;
                case 'x': xa[xi++] = slot; break;
                case 'y': xa[xi++] = static_cast<unsigned char*>(slot) + 0x10; break;
                case 'z': xa[xi++] = static_cast<unsigned char*>(slot) + 0x18; break;
                case 'c': xa[xi++] = s.auxBuf + 0x100; break;
                case 'd': xa[xi++] = s.auxBuf + 0x180; break;
                case 'r': xa[xi++] = s.auxBuf + 0x480; break;
                case 's': xa[xi++] = s.auxBuf + 0x700; break;
                case 'P': xa[xi++] = s.auxBuf + 0x600 + (j & 7) * 8; break;
                case 'E': xa[xi++] = s.auxBuf + 0x640 + (j & 7) * 8; break;
                case 'm': xa[xi++] = s.matBuf; break;
                case 'I': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>(kSmall[(iter + j) & 3]));
                          break;
                case 'B': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>((iter + j) & 1));
                          break;
                case 'F': sa[si++] = 0.5f + 0.25f * (iter + j); break;
                case 'V':
                    sa[si++] = 10.0f + iter + j;
                    sa[si++] = 20.0f + j;
                    sa[si++] = 3.0f;
                    break;
                case 'W':
                    sa[si++] = 10.0f + iter + j;
                    sa[si++] = 20.0f + j;
                    break;
                default: xa[xi++] = s.auxBuf; break;
                }
            }
            g_rec.reset();
            void* fn = origSide ? fnO : fnR;
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                const float v = reinterpret_cast<FnF>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], sa[0], sa[1], sa[2], sa[3], sa[4],
                    sa[5], sa[6], sa[7]);
                if (origSide) fretO = v; else fretR = v;
            } else if (retKind == 2) {
                const Vec v = reinterpret_cast<FnV>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], sa[0], sa[1], sa[2], sa[3], sa[4],
                    sa[5], sa[6], sa[7]);
                if (origSide) vretO = v; else vretR = v;
            } else {
                void* v = reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], sa[0], sa[1], sa[2], sa[3], sa[4],
                    sa[5], sa[6], sa[7]);
                if (origSide) retO = v; else retR = v;
            }
            if (origSide) recO = g_rec; else recR = g_rec;
        }
        if (!(e.flags & 2)) {
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                c.expectF32(fretO, fretR, e.sym);
            } else if (retKind == 2) {
                c.expectF32(vretO.x, vretR.x, e.sym);
                c.expectF32(vretO.y, vretR.y, e.sym);
                c.expectF32(vretO.z, vretR.z, e.sym);
            } else {
                c.expectEq<long>(ptrClass(g.o, retO),
                                 ptrClass(g.r, retR), e.sym);
            }
        }
        expectRecEq(c, g, recO, recR, e.sym);
        expectSideState(c, g, fnO, fnR, iter, e.sym);
    }
}

const Entry kEntries[] = {
    {"_ZNK17CTaskComplexBeCop5CloneEv", "_ZTV17CTaskComplexBeCop", "", 0}, // CTaskComplexBeCop::Clone() const
    {"_ZN6CCover4InitEv", "", "", 1}, // CCover::Init()
    {"_ZN6CCover6UpdateEv", "", "", 1}, // CCover::Update()
    {"_ZN6CCover13AddCoverPointEiP7CEntityP7CVectorah", "", "IexII", 1}, // CCover::AddCoverPoint(int, CEntity*, CVector*, signed char, unsigned char)
    {"_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding", "", "e", 1}, // CCover::ShouldThisBuildingHaveItsCoverPointsCreated(CBuilding*)
    {"_ZN6CCover30RemoveCoverPointsForThisEntityEP7CEntity", "", "e", 1}, // CCover::RemoveCoverPointsForThisEntity(CEntity*)
    {"_ZN6CCover30FindCoverPointsForThisBuildingEP9CBuilding", "", "e", 1}, // CCover::FindCoverPointsForThisBuilding(CBuilding*)
    {"_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_", "", "cIxxVV", 1}, // CCover::DoLineCheckWithinObject(CColTriangle*, int, CVector*, CVector*, CVector, CVector)
    {"_ZN6CCover24FindAndReserveCoverPointEP4CPedR7CVectorb", "", "pxB", 1}, // CCover::FindAndReserveCoverPoint(CPed*, CVector&, bool)
    {"_ZN11CCoverPoint23CanAccomodateAnotherPedEv", "_ZTV11CCoverPoint", "", 0}, // CCoverPoint::CanAccomodateAnotherPed()
    {"_ZN6CCover25FindCoordinatesCoverPointEP11CCoverPointP4CPedR7CVectorS5_", "", "apxx", 1}, // CCover::FindCoordinatesCoverPoint(CCoverPoint*, CPed*, CVector&, CVector&)
    {"_ZN6CCover31DoesCoverPointStillProvideCoverEP11CCoverPoint7CVector", "", "aV", 1}, // CCover::DoesCoverPointStillProvideCover(CCoverPoint*, CVector)
    {"_Z29GetPlayerRelationshipRecorderv", "", "", 1}, // GetPlayerRelationshipRecorder()
    {"_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleRunNamedAnim::FinishRunAnimMovePedCB(CAnimBlendAssociation*, void*)
    {"_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed", "_ZTV16CTaskSimpleFight", "p", 0}, // CTaskSimpleFight::SetPlayerMoveAnim(CPlayerPed*)
    {"_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda", "_ZTV16CTaskSimpleFight", "pI", 0}, // CTaskSimpleFight::GetAvailableComboSet(CPed*, signed char)
    {"_ZN16CTaskSimpleFight9StartAnimEP4CPedi", "_ZTV16CTaskSimpleFight", "pI", 0}, // CTaskSimpleFight::StartAnim(CPed*, int)
    {"_ZN16CTaskSimpleFight11FightStrikeEP4CPedR7CVector", "_ZTV16CTaskSimpleFight", "px", 0}, // CTaskSimpleFight::FightStrike(CPed*, CVector&)
    {"_ZN16CTaskSimpleFight12ControlFightEP7CEntitya", "_ZTV16CTaskSimpleFight", "eI", 0}, // CTaskSimpleFight::ControlFight(CEntity*, signed char)
    {"_ZNK16CTaskSimpleFight8GetRangeEv", "_ZTV16CTaskSimpleFight", "", 4}, // CTaskSimpleFight::GetRange() const
    {"_ZN16CTaskSimpleFight18BeHitWhileBlockingEP4CPedS1_aa", "_ZTV16CTaskSimpleFight", "ppII", 0}, // CTaskSimpleFight::BeHitWhileBlocking(CPed*, CPed*, signed char, signed char)
    {"_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s", "_ZTV16CTaskSimpleFight", "ppxxI", 0}, // CTaskSimpleFight::FightHitPed(CPed*, CPed*, CVector&, CVector&, short)
    {"_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh", "_ZTV16CTaskSimpleFight", "pexxII", 0}, // CTaskSimpleFight::FightHitCar(CPed*, CVehicle*, CVector&, CVector&, short, unsigned char)
    {"_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh", "_ZTV16CTaskSimpleFight", "pexxII", 0}, // CTaskSimpleFight::FightHitObj(CPed*, CObject*, CVector&, CVector&, short, unsigned char)
    {"_ZN16CTaskSimpleFight13FightSetUpColEf", "_ZTV16CTaskSimpleFight", "F", 0}, // CTaskSimpleFight::FightSetUpCol(float)
    {"_ZN16CTaskSimpleFight12GetComboTypeEPc", "", "s", 1}, // CTaskSimpleFight::GetComboType(char*)
    {"_ZN17CTaskSimpleUseGun5ResetEP4CPedP7CEntity7CVectoras", "_ZTV17CTaskSimpleUseGun", "peVII", 0}, // CTaskSimpleUseGun::Reset(CPed*, CEntity*, CVector, signed char, short)
    {"_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf", "_ZTV17CTaskSimpleUseGun", "pF", 0}, // CTaskSimpleUseGun::RemoveStanceAnims(CPed*, float)
    {"_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya", "_ZTV17CTaskSimpleUseGun", "peI", 0}, // CTaskSimpleUseGun::ControlGun(CPed*, CEntity*, signed char)
    {"_ZN17CTaskSimpleUseGun23PlayerPassiveControlGunEv", "_ZTV17CTaskSimpleUseGun", "", 0}, // CTaskSimpleUseGun::PlayerPassiveControlGun()
    {"_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D", "_ZTV17CTaskSimpleUseGun", "x", 0}, // CTaskSimpleUseGun::ControlGunMove(CVector2D*)
    {"_ZN17CTaskSimpleUseGun7FireGunEP4CPedb", "_ZTV17CTaskSimpleUseGun", "pB", 0}, // CTaskSimpleUseGun::FireGun(CPed*, bool)
    {"_ZN17CTaskSimpleUseGun14StartCountDownEhb", "_ZTV17CTaskSimpleUseGun", "IB", 0}, // CTaskSimpleUseGun::StartCountDown(unsigned char, bool)
    {"_ZN17CTaskSimpleUseGun17RequirePistolWhipEP4CPedP7CEntity", "", "pe", 1}, // CTaskSimpleUseGun::RequirePistolWhip(CPed*, CEntity*)
    {"_ZN21CTaskSimpleGunControl16ChangeFiringTaskEaP7CEntityP7CVectorS3_", "_ZTV21CTaskSimpleGunControl", "Iexx", 0}, // CTaskSimpleGunControl::ChangeFiringTask(signed char, CEntity*, CVector*, CVector*)
    {"_ZN26CTaskSimpleThrowProjectile12ControlThrowEbP7CEntityP7CVector", "_ZTV26CTaskSimpleThrowProjectile", "Bex", 0}, // CTaskSimpleThrowProjectile::ControlThrow(bool, CEntity*, CVector*)
    {"_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h", "_ZTV18CTaskSimpleChoking", "ppI", 0}, // CTaskSimpleChoking::UpdateChoke(CPed*, CPed*, unsigned char)
    {"_ZN22CTaskSimpleGangDriveBy25LineOfSightClearForAttackEP4CPedR7CVector", "_ZTV22CTaskSimpleGangDriveBy", "px", 0}, // CTaskSimpleGangDriveBy::LineOfSightClearForAttack(CPed*, CVector&)
    {"_ZNK26CTaskComplexKillAllThreats16GetNextThreatPedER4CPed", "_ZTV26CTaskComplexKillAllThreats", "p", 0}, // CTaskComplexKillAllThreats::GetNextThreatPed(CPed&) const
    {"_ZNK30CTaskComplexKillPedGroupOnFoot28ComputeNearestLivingGroupPedERK4CPedb", "_ZTV30CTaskComplexKillPedGroupOnFoot", "pB", 0}, // CTaskComplexKillPedGroupOnFoot::ComputeNearestLivingGroupPed(CPed const&, bool) const
    {"_ZNK36CTaskComplexSeekCoverUntilTargetDead12GetTargetPedEv", "_ZTV36CTaskComplexSeekCoverUntilTargetDead", "", 0}, // CTaskComplexSeekCoverUntilTargetDead::GetTargetPed() const
    {"_ZN14CTaskSimpleDie15FinishAnimDieCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleDie::FinishAnimDieCB(CAnimBlendAssociation*, void*)
    {"_ZNK20CTaskComplexDieInCar28PreparePedVehicleForPedDeathEP8CVehicle", "_ZTV20CTaskComplexDieInCar", "e", 0}, // CTaskComplexDieInCar::PreparePedVehicleForPedDeath(CVehicle*) const
    {"_ZN18CTaskSimpleSitIdle8SetTimerEi", "_ZTV18CTaskSimpleSitIdle", "I", 0}, // CTaskSimpleSitIdle::SetTimer(int)
    {"_ZN20CTaskComplexSunbathe23ShouldLoadSunbatheAnimsEv", "_ZTV20CTaskComplexSunbathe", "", 0}, // CTaskComplexSunbathe::ShouldLoadSunbatheAnims()
    {"_ZN20CTaskComplexSunbathe11CanSunbatheEv", "", "", 1}, // CTaskComplexSunbathe::CanSunbathe()
    {"_ZN14CTaskSequences4SaveEv", "", "", 1}, // CTaskSequences::Save()
    {"_ZN14CTaskSequences4LoadEv", "", "", 1}, // CTaskSequences::Load()
    {"_ZN14CTaskSequences4InitEv", "", "", 1}, // CTaskSequences::Init()
    {"_ZN14CTaskSequences18CleanUpForShutdownEv", "", "", 1}, // CTaskSequences::CleanUpForShutdown()
    {"_ZN14CTaskSequences16GetAvailableSlotEh", "", "I", 1}, // CTaskSequences::GetAvailableSlot(unsigned char)
    {"_ZN30CTaskComplexUsePairedAttractor14SetPartnershipEP4CPedbPK19CScriptedEffectPair", "_ZTV30CTaskComplexUsePairedAttractor", "pBa", 0}, // CTaskComplexUsePairedAttractor::SetPartnership(CPed*, bool, CScriptedEffectPair const*)
    {"_ZN30CTaskComplexUsePairedAttractor16ClearPartnershipEv", "_ZTV30CTaskComplexUsePairedAttractor", "", 0}, // CTaskComplexUsePairedAttractor::ClearPartnership()
    {"_ZN18CTaskComplexOnFire17ComputeFireDamageEP4CPedR18CPedDamageResponse", "", "pa", 1}, // CTaskComplexOnFire::ComputeFireDamage(CPed*, CPedDamageResponse&)
    {"_ZNK20CTaskSimpleIKManager5CloneEv", "_ZTV20CTaskSimpleIKManager", "", 0}, // CTaskSimpleIKManager::Clone() const
    {"_ZN20CTaskSimpleIKManager14AddIKChainTaskEP18CTaskSimpleIKChaini", "_ZTV20CTaskSimpleIKManager", "tI", 0}, // CTaskSimpleIKManager::AddIKChainTask(CTaskSimpleIKChain*, int)
    {"_ZN20CTaskSimpleIKManager17RemoveIKChainTaskEi", "_ZTV20CTaskSimpleIKManager", "I", 0}, // CTaskSimpleIKManager::RemoveIKChainTask(int)
    {"_ZN20CTaskSimpleIKManager8BlendOutEii", "_ZTV20CTaskSimpleIKManager", "II", 0}, // CTaskSimpleIKManager::BlendOut(int, int)
    {"_ZN18CTaskSimpleIKChain8BlendOutEi", "_ZTV18CTaskSimpleIKChain", "I", 0}, // CTaskSimpleIKChain::BlendOut(int)
    {"_ZN20CTaskSimpleIKManager11IsSlotEmptyEi", "_ZTV20CTaskSimpleIKManager", "I", 0}, // CTaskSimpleIKManager::IsSlotEmpty(int)
    {"_ZN20CTaskSimpleIKManager13GetTaskAtSlotEi", "_ZTV20CTaskSimpleIKManager", "I", 0}, // CTaskSimpleIKManager::GetTaskAtSlot(int)
    {"_ZN18CTaskSimpleIKChain10GetIKChainEv", "_ZTV18CTaskSimpleIKChain", "", 0}, // CTaskSimpleIKChain::GetIKChain()
    {"_ZN19CTaskSimpleIKLookAt16UpdateLookAtInfoEPcP4CPedP7CEntityii5RwV3dhfii", "_ZTV19CTaskSimpleIKLookAt", "speIIVIFII", 0}, // CTaskSimpleIKLookAt::UpdateLookAtInfo(char*, CPed*, CEntity*, int, int, RwV3d, unsigned char, float, int, int)
    {"_ZN19CTaskSimpleIKLookAt15GetLookAtEntityEv", "_ZTV19CTaskSimpleIKLookAt", "", 0}, // CTaskSimpleIKLookAt::GetLookAtEntity()
    {"_ZN19CTaskSimpleIKLookAt15GetLookAtOffsetEv", "_ZTV19CTaskSimpleIKLookAt", "", 8}, // CTaskSimpleIKLookAt::GetLookAtOffset()
    {"_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi", "_ZTV21CTaskSimpleIKPointArm", "seIVFI", 0}, // CTaskSimpleIKPointArm::UpdatePointArmInfo(char*, CEntity*, int, RwV3d, float, int)
    {"_ZN21CTaskSimpleIKPointArm16GetPointAtEntityEv", "_ZTV21CTaskSimpleIKPointArm", "", 0}, // CTaskSimpleIKPointArm::GetPointAtEntity()
    {"_ZNK43CTaskComplexUseClosestFreeScriptedAttractor32ComputeClosestFreeScriptedEffectERK4CPed", "_ZTV43CTaskComplexUseClosestFreeScriptedAttractor", "p", 0}, // CTaskComplexUseClosestFreeScriptedAttractor::ComputeClosestFreeScriptedEffect(CPed const&) const
    {"_ZN23CScriptedBrainTaskStore7SetTaskEP4CPedP5CTask", "", "pt", 1}, // CScriptedBrainTaskStore::SetTask(CPed*, CTask*)
    {"_ZN23CScriptedBrainTaskStore5ClearEP5CTask", "", "t", 1}, // CScriptedBrainTaskStore::Clear(CTask*)
    {"_ZNK23CTaskSimpleTriggerEvent5CloneEv", "_ZTV23CTaskSimpleTriggerEvent", "", 0}, // CTaskSimpleTriggerEvent::Clone() const
    {"_ZN20CTaskComplexEnterCar12GetTargetPosEv", "_ZTV20CTaskComplexEnterCar", "", 8}, // CTaskComplexEnterCar::GetTargetPos()
    {"_ZN20CTaskComplexEnterCar22GetCameraStickModifierEP4CPedfRfS2_S2_S2_", "_ZTV20CTaskComplexEnterCar", "pFzzzz", 0}, // CTaskComplexEnterCar::GetCameraStickModifier(CPed*, float, float&, float&, float&, float&)
    {"_ZN20CTaskComplexEnterCar21GetCameraAvoidVehicleEv", "_ZTV20CTaskComplexEnterCar", "", 0}, // CTaskComplexEnterCar::GetCameraAvoidVehicle()
    {"_ZN20CTaskComplexEnterCar31ComputeTargetDoorOppositeToFlagEv", "_ZTV20CTaskComplexEnterCar", "", 0}, // CTaskComplexEnterCar::ComputeTargetDoorOppositeToFlag()
    {"_ZN33CTaskComplexEnterCarAsDriverTimed9StopTimerEPK6CEvent", "_ZTV33CTaskComplexEnterCarAsDriverTimed", "n", 0}, // CTaskComplexEnterCarAsDriverTimed::StopTimer(CEvent const*)
    {"_ZN36CTaskComplexEnterCarAsPassengerTimed9StopTimerEPK6CEvent", "_ZTV36CTaskComplexEnterCarAsPassengerTimed", "n", 0}, // CTaskComplexEnterCarAsPassengerTimed::StopTimer(CEvent const*)
    {"_ZNK35CTaskComplexLeaveCarAsPassengerWait23GetNextPassengerToLeaveEv", "_ZTV35CTaskComplexLeaveCarAsPassengerWait", "", 0}, // CTaskComplexLeaveCarAsPassengerWait::GetNextPassengerToLeave() const
    {"_ZN19CTaskSimpleCarDrive14ProcessBoppingEP4CPedh", "_ZTV19CTaskSimpleCarDrive", "pI", 0}, // CTaskSimpleCarDrive::ProcessBopping(CPed*, unsigned char)
    {"_ZN19CTaskSimpleCarDrive9IsBoppingEv", "_ZTV19CTaskSimpleCarDrive", "", 0}, // CTaskSimpleCarDrive::IsBopping()
    {"_ZN19CTaskSimpleCarDrive11StopBoppingEv", "_ZTV19CTaskSimpleCarDrive", "", 0}, // CTaskSimpleCarDrive::StopBopping()
    {"_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleCarDrive::FinishAnimCloseDoorRollingCB(CAnimBlendAssociation*, void*)
    {"_ZN19CTaskSimpleCarDrive14GetPedsBopInfoEP4CPedPiS2_", "_ZTV19CTaskSimpleCarDrive", "pyy", 0}, // CTaskSimpleCarDrive::GetPedsBopInfo(CPed*, int*, int*)
    {"_ZN19CTaskSimpleCarDrive13UpdateBoppingEv", "_ZTV19CTaskSimpleCarDrive", "", 0}, // CTaskSimpleCarDrive::UpdateBopping()
    {"_ZN19CTaskSimpleCarDrive18ProcessHeadBoppingEP4CPedhf", "_ZTV19CTaskSimpleCarDrive", "pIF", 0}, // CTaskSimpleCarDrive::ProcessHeadBopping(CPed*, unsigned char, float)
    {"_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf", "_ZTV19CTaskSimpleCarDrive", "pIF", 0}, // CTaskSimpleCarDrive::ProcessArmBopping(CPed*, unsigned char, float)
    {"_ZNK20CTaskComplexCarDrive8SetUpCarEv", "_ZTV20CTaskComplexCarDrive", "", 0}, // CTaskComplexCarDrive::SetUpCar() const
    {"_ZNK26CTaskComplexCarDriveWander8SetUpCarEv", "_ZTV26CTaskComplexCarDriveWander", "", 0}, // CTaskComplexCarDriveWander::SetUpCar() const
    {"_ZNK27CTaskComplexCarDriveMission8SetUpCarEv", "_ZTV27CTaskComplexCarDriveMission", "", 0}, // CTaskComplexCarDriveMission::SetUpCar() const
    {"_ZNK24CTaskComplexDriveToPoint8SetUpCarEv", "_ZTV24CTaskComplexDriveToPoint", "", 0}, // CTaskComplexDriveToPoint::SetUpCar() const
    {"_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi", "_ZTV24CTaskComplexDriveToPoint", "pEI", 0}, // CTaskComplexDriveToPoint::IsTargetBlocked(CPed*, CEntity**, int) const
    {"_ZNK36CTaskComplexGoToCarDoorAndStandStill16IsVehicleInRangeERK4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", "p", 0}, // CTaskComplexGoToCarDoorAndStandStill::IsVehicleInRange(CPed const&) const
    {"_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", "p", 0}, // CTaskComplexGoToCarDoorAndStandStill::ComputeRouteToDoor(CPed const&)
    {"_ZNK33CTaskSimpleCarOpenDoorFromOutside13ComputeAnimIDERiS0_", "_ZTV33CTaskSimpleCarOpenDoorFromOutside", "yy", 0}, // CTaskSimpleCarOpenDoorFromOutside::ComputeAnimID(int&, int&) const
    {"_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleCarOpenDoorFromOutside::FinishAnimCarOpenDoorFromOutsideCB(CAnimBlendAssociation*, void*)
    {"_ZNK33CTaskSimpleCarCloseDoorFromInside13ComputeAnimIDERiS0_", "_ZTV33CTaskSimpleCarCloseDoorFromInside", "yy", 0}, // CTaskSimpleCarCloseDoorFromInside::ComputeAnimID(int&, int&) const
    {"_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleCarCloseDoorFromInside::FinishAnimCarCloseDoorFromInsideCB(CAnimBlendAssociation*, void*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutside13ComputeAnimIDERiS0_", "_ZTV34CTaskSimpleCarCloseDoorFromOutside", "yy", 0}, // CTaskSimpleCarCloseDoorFromOutside::ComputeAnimID(int&, int&)
    {"_ZN19CTaskSimpleCarGetIn17GetPositionInAnimEv", "_ZTV19CTaskSimpleCarGetIn", "", 4}, // CTaskSimpleCarGetIn::GetPositionInAnim()
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse17IsValidTargetDoorEi", "", "I", 1}, // CTaskSimpleCarWaitForDoorNotToBeInUse::IsValidTargetDoor(int)
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse20CheckDoorsFreeOfPedsERK8CVehicleiRbS3_", "", "eIyy", 1}, // CTaskSimpleCarWaitForDoorNotToBeInUse::CheckDoorsFreeOfPeds(CVehicle const&, int, bool&, bool&)
    {"_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector", "_ZTV48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse", "x", 0}, // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::ComputeTarget(CVector&) const
    {"_ZN20CTaskSimpleCarGetOut13ComputeAnimIDERiS0_", "_ZTV20CTaskSimpleCarGetOut", "yy", 0}, // CTaskSimpleCarGetOut::ComputeAnimID(int&, int&)
    {"_ZN21CTaskSimpleCarJumpOut13ComputeAnimIDERiS0_", "_ZTV21CTaskSimpleCarJumpOut", "yy", 0}, // CTaskSimpleCarJumpOut::ComputeAnimID(int&, int&)
    {"_ZN23CTaskSimpleCarSetPedOut25PositionPedOutOfCollisionEP4CPedP8CVehiclei", "", "peI", 1}, // CTaskSimpleCarSetPedOut::PositionPedOutOfCollision(CPed*, CVehicle*, int)
    {"_ZNK28CTaskSimpleCarSlowDragPedOut13ComputeAnimIDERiS0_", "_ZTV28CTaskSimpleCarSlowDragPedOut", "yy", 0}, // CTaskSimpleCarSlowDragPedOut::ComputeAnimID(int&, int&) const
    {"_Z10SayJackingP4CPedS0_P8CVehiclej", "", "ppeI", 1}, // SayJacking(CPed*, CPed*, CVehicle*, unsigned int)
    {"_Z9SayJackedP4CPedP8CVehiclej", "", "peI", 1}, // SayJacked(CPed*, CVehicle*, unsigned int)
    {"_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleCarSlowDragPedOut::FinishAnimCarSlowDragPedOutCB(CAnimBlendAssociation*, void*)
    {"_ZNK30CTaskSimpleCarSlowBeDraggedOut13ComputeAnimIDERiS0_", "_ZTV30CTaskSimpleCarSlowBeDraggedOut", "yy", 0}, // CTaskSimpleCarSlowBeDraggedOut::ComputeAnimID(int&, int&) const
    {"_ZNK21CTaskSimpleCarFallOut13ComputeAnimIDERiS0_", "_ZTV21CTaskSimpleCarFallOut", "yy", 0}, // CTaskSimpleCarFallOut::ComputeAnimID(int&, int&) const
    {"_ZN21CTaskSimpleCarFallOut19FinishAnimFallOutCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleCarFallOut::FinishAnimFallOutCB(CAnimBlendAssociation*, void*)
    {"_ZN33CTaskComplexGoToBoatSteeringWheel16ComputeTargetPosEv", "_ZTV33CTaskComplexGoToBoatSteeringWheel", "", 0}, // CTaskComplexGoToBoatSteeringWheel::ComputeTargetPos()
    {"_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPedRK8CVehicleR7CVectorRibbb", "", "pexyBBB", 1}, // CCarEnterExit::GetNearestCarPassengerDoor(CPed const&, CVehicle const&, CVector&, int&, bool, bool, bool)
    {"_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector", "", "eIx", 1}, // CCarEnterExit::IsRoomForPedToLeaveCar(CVehicle const&, int, CVector*)
    {"_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei", "", "eI", 9}, // CCarEnterExit::GetPositionToOpenCarDoor(CVehicle const&, int)
    {"_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi", "", "pexy", 1}, // CCarEnterExit::GetNearestCarDoor(CPed const&, CVehicle const&, CVector&, int&)
    {"_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicleCollisionModelERK4CPedR8CVehicleRK7CVector", "", "pex", 1}, // CCarEnterExit::IsPathToDoorBlockedByVehicleCollisionModel(CPed const&, CVehicle&, CVector const&)
    {"_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib", "", "eIB", 1}, // CCarEnterExit::ComputeDoorFlag(CVehicle const&, int, bool)
    {"_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib", "", "eIB", 1}, // CCarEnterExit::ComputeOppositeDoorFlag(CVehicle const&, int, bool)
    {"_ZN13CCarEnterExit16IsDriverDoorFlagERK8CVehiclehb", "", "eIB", 1}, // CCarEnterExit::IsDriverDoorFlag(CVehicle const&, unsigned char, bool)
    {"_ZN13CCarEnterExit14IsCarDoorInUseERK8CVehicleii", "", "eII", 1}, // CCarEnterExit::IsCarDoorInUse(CVehicle const&, int, int)
    {"_ZN13CCarEnterExit14IsCarDoorReadyERK8CVehiclei", "", "eI", 1}, // CCarEnterExit::IsCarDoorReady(CVehicle const&, int)
    {"_ZN13CCarEnterExit16CarHasDoorToOpenERK8CVehiclei", "", "eI", 1}, // CCarEnterExit::CarHasDoorToOpen(CVehicle const&, int)
    {"_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei", "", "eI", 1}, // CCarEnterExit::CarHasDoorToClose(CVehicle const&, int)
    {"_ZN13CCarEnterExit18CarHasOpenableDoorERK8CVehicleiRK4CPed", "", "eIp", 1}, // CCarEnterExit::CarHasOpenableDoor(CVehicle const&, int, CPed const&)
    {"_ZN13CCarEnterExit23CarHasPartiallyOpenDoorERK8CVehiclei", "", "eI", 1}, // CCarEnterExit::CarHasPartiallyOpenDoor(CVehicle const&, int)
    {"_ZN13CCarEnterExit12IsPedHealthyERK4CPed", "", "p", 1}, // CCarEnterExit::IsPedHealthy(CPed const&)
    {"_ZN13CCarEnterExit22IsCarQuickJackPossibleERK8CVehicleiRK4CPed", "", "eIp", 1}, // CCarEnterExit::IsCarQuickJackPossible(CVehicle const&, int, CPed const&)
    {"_ZN13CCarEnterExit21ComputeQuickJackedPedERK8CVehiclei", "", "eI", 1}, // CCarEnterExit::ComputeQuickJackedPed(CVehicle const&, int)
    {"_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed", "", "ep", 1}, // CCarEnterExit::IsVehicleStealable(CVehicle const&, CPed const&)
    {"_ZN13CCarEnterExit18IsClearToDriveAwayERK8CVehicle", "", "e", 1}, // CCarEnterExit::IsClearToDriveAway(CVehicle const&)
    {"_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed", "", "ep", 1}, // CCarEnterExit::ComputeTargetDoorToExit(CVehicle const&, CPed const&)
    {"_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei", "", "eI", 1}, // CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(CVehicle const&, int)
    {"_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask", "", "peIt", 1}, // CCarEnterExit::IsPlayerToQuitCarEnter(CPed const&, CVehicle const&, int, CTask*)
    {"_ZN13CCarEnterExit34MakeUndraggedPassengerPedsLeaveCarERK8CVehiclePK4CPedS5_", "", "epp", 1}, // CCarEnterExit::MakeUndraggedPassengerPedsLeaveCar(CVehicle const&, CPed const*, CPed const*)
    {"_ZN13CCarEnterExit30MakeUndraggedDriverPedLeaveCarERK8CVehicleRK4CPed", "", "ep", 1}, // CCarEnterExit::MakeUndraggedDriverPedLeaveCar(CVehicle const&, CPed const&)
    {"_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed", "", "p", 1}, // CCarEnterExit::RemoveCarSitAnim(CPed const&)
    {"_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed", "", "p", 1}, // CCarEnterExit::RemoveGetInAnims(CPed const&)
    {"_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb", "", "epB", 1}, // CCarEnterExit::AddInCarAnim(CVehicle const&, CPed*, bool)
    {"_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv", "", "", 1}, // CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle()
    {"_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation", "_ZTV28CTaskUtilityLineUpPedWithCar", "peA", 0}, // CTaskUtilityLineUpPedWithCar::ProcessPed(CPed*, CVehicle*, CAnimBlendAssociation*)
    {"_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation", "_ZTV28CTaskUtilityLineUpPedWithCar", "eFA", 8}, // CTaskUtilityLineUpPedWithCar::GetPositionToOpenCarDoor(CVehicle*, float, CAnimBlendAssociation*)
    {"_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation", "_ZTV28CTaskUtilityLineUpPedWithCar", "eFA", 8}, // CTaskUtilityLineUpPedWithCar::GetLocalPositionToOpenCarDoor(CVehicle*, float, CAnimBlendAssociation*)
    {"_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib", "", "peIB", 1}, // CCarEnterExit::QuitEnteringCar(CPed*, CVehicle*, int, bool)
    {"_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib", "", "peIB", 1}, // CCarEnterExit::SetPedInCarDirect(CPed*, CVehicle*, int, bool)
    {"_ZNK23CTaskComplexEvasiveStep20ComputeTargetHeadingEv", "_ZTV23CTaskComplexEvasiveStep", "", 4}, // CTaskComplexEvasiveStep::ComputeTargetHeading() const
    {"_ZNK31CTaskComplexEvasiveDiveAndGetUp20ComputeTargetHeadingEv", "_ZTV31CTaskComplexEvasiveDiveAndGetUp", "", 4}, // CTaskComplexEvasiveDiveAndGetUp::ComputeTargetHeading() const
    {"_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle", "", "pe", 9}, // CTaskComplexHitPedWithCar::ComputeEvasiveStepMoveDir(CPed const&, CVehicle*)
    {"_ZNK25CTaskSimpleKillPedWithCar16SetPlayerPadJoltEv", "_ZTV25CTaskSimpleKillPedWithCar", "", 0}, // CTaskSimpleKillPedWithCar::SetPlayerPadJolt() const
    {"_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei", "_ZTV24CTaskComplexWalkRoundCar", "eI", 0}, // CTaskComplexWalkRoundCar::SetNewVehicle(CVehicle*, int)
    {"_ZNK24CTaskComplexWalkRoundCar12GoingForDoorEv", "_ZTV24CTaskComplexWalkRoundCar", "", 0}, // CTaskComplexWalkRoundCar::GoingForDoor() const
    {"_ZNK36CTaskComplexWalkRoundBuildingAttempt14ComputeMoveDirERK4CPedR7CVector", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "px", 0}, // CTaskComplexWalkRoundBuildingAttempt::ComputeMoveDir(CPed const&, CVector&) const
    {"_ZNK36CTaskComplexWalkRoundBuildingAttempt18AddNormalToMoveDirER7CVector", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "x", 0}, // CTaskComplexWalkRoundBuildingAttempt::AddNormalToMoveDir(CVector&) const
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "p", 0}, // CTaskComplexWalkRoundBuildingAttempt::ComputeRoute(CPed const&)
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt16ComputeCrapRouteERK4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "p", 0}, // CTaskComplexWalkRoundBuildingAttempt::ComputeCrapRoute(CPed const&)
    {"_ZNK24CTaskComplexEvasiveCower20ComputeTargetHeadingEv", "_ZTV24CTaskComplexEvasiveCower", "", 4}, // CTaskComplexEvasiveCower::ComputeTargetHeading() const
    {"_ZN25CTaskComplexWalkRoundFire19ComputeDetourTargetERK4CPedR7CVector", "_ZTV25CTaskComplexWalkRoundFire", "px", 0}, // CTaskComplexWalkRoundFire::ComputeDetourTarget(CPed const&, CVector&)
    {"_ZN18CTaskSimpleGiveCPR19FinishGiveCPRAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleGiveCPR::FinishGiveCPRAnimCB(CAnimBlendAssociation*, void*)
    {"_ZNK25CTaskComplexTreatAccident14ComputeHeadingERK4CPed", "_ZTV25CTaskComplexTreatAccident", "p", 4}, // CTaskComplexTreatAccident::ComputeHeading(CPed const&) const
    {"_ZN32CTaskComplexMedicTreatInjuredPed23CalcTargetPosWithOffsetEP4CPedS1_", "_ZTV32CTaskComplexMedicTreatInjuredPed", "pp", 0}, // CTaskComplexMedicTreatInjuredPed::CalcTargetPosWithOffset(CPed*, CPed*)
    {"_ZN32CTaskComplexMedicTreatInjuredPed18GetNearestAccidentERK7CVector", "_ZTV32CTaskComplexMedicTreatInjuredPed", "x", 0}, // CTaskComplexMedicTreatInjuredPed::GetNearestAccident(CVector const&)
    {"_ZN32CTaskComplexMedicTreatInjuredPed30CreateDealWithNextAccidentTaskEP4CPedP9CAccident", "_ZTV32CTaskComplexMedicTreatInjuredPed", "pe", 0}, // CTaskComplexMedicTreatInjuredPed::CreateDealWithNextAccidentTask(CPed*, CAccident*)
    {"_ZN32CTaskComplexMedicTreatInjuredPed31GetNearestAccidentExceptThisOneERK7CVectorP9CAccident", "_ZTV32CTaskComplexMedicTreatInjuredPed", "xe", 0}, // CTaskComplexMedicTreatInjuredPed::GetNearestAccidentExceptThisOne(CVector const&, CAccident*)
    {"_ZNK26CTaskComplexPresentIDToCop20ComputeTargetHeadingERK4CPed", "_ZTV26CTaskComplexPresentIDToCop", "p", 4}, // CTaskComplexPresentIDToCop::ComputeTargetHeading(CPed const&) const
    {"_ZN21CTaskComplexFleePoint15SetFleePositionERK7CVectorfb", "_ZTV21CTaskComplexFleePoint", "xFB", 0}, // CTaskComplexFleePoint::SetFleePosition(CVector const&, float, bool)
    {"_ZN26CTaskComplexSmartFleePoint15SetFleePositionERK7CVectorfb", "_ZTV26CTaskComplexSmartFleePoint", "xFB", 0}, // CTaskComplexSmartFleePoint::SetFleePosition(CVector const&, float, bool)
    {"_ZN22CTaskComplexGangLeader19ShouldLoadGangAnimsEv", "", "", 1}, // CTaskComplexGangLeader::ShouldLoadGangAnims()
    {"_ZN22CTaskComplexGangLeader15TryToPassObjectEP4CPedP9CPedGroup", "", "pg", 1}, // CTaskComplexGangLeader::TryToPassObject(CPed*, CPedGroup*)
    {"_ZN22CTaskComplexGangLeader24GetRandomGangAmbientAnimEP4CPedP7CEntity", "_ZTV22CTaskComplexGangLeader", "pe", 0}, // CTaskComplexGangLeader::GetRandomGangAmbientAnim(CPed*, CEntity*)
    {"_ZN22CTaskComplexGangLeader17DoGangAbuseSpeechEP4CPedS1_", "", "pp", 1}, // CTaskComplexGangLeader::DoGangAbuseSpeech(CPed*, CPed*)
    {"_ZN22CTaskComplexGangLeader18DoGangAttackSpeechEP4CPedS1_", "", "pp", 1}, // CTaskComplexGangLeader::DoGangAttackSpeech(CPed*, CPed*)
    {"_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf", "_ZTV24CTaskComplexGangFollower", "gpIVF", 2}, // CTaskComplexGangFollower::CTaskComplexGangFollower(CPedGroup*, CPed*, unsigned char, CVector, float)
    {"_ZN24CTaskComplexGangFollowerC2EP9CPedGroupP4CPedh7CVectorf", "_ZTV24CTaskComplexGangFollower", "gpIVF", 2}, // CTaskComplexGangFollower::CTaskComplexGangFollower(CPedGroup*, CPed*, unsigned char, CVector, float)
    {"_ZNK24CTaskComplexGangFollower5CloneEv", "_ZTV24CTaskComplexGangFollower", "", 0}, // CTaskComplexGangFollower::Clone() const
    {"_ZN24CTaskComplexGangFollower23CalculateOffsetPositionER7CVector", "_ZTV24CTaskComplexGangFollower", "x", 0}, // CTaskComplexGangFollower::CalculateOffsetPosition(CVector&)
    {"_ZN24CTaskComplexGangFollower15SetFollowLeaderEh", "_ZTV24CTaskComplexGangFollower", "I", 0}, // CTaskComplexGangFollower::SetFollowLeader(unsigned char)
    {"_ZN24CTaskSimpleGoToPointFine9BaseRatioE10eMoveState", "", "I", 5}, // CTaskSimpleGoToPointFine::BaseRatio(eMoveState)
    {"_ZN24CTaskSimpleGoToPointFine12SetTargetPosE7CVector", "_ZTV24CTaskSimpleGoToPointFine", "V", 0}, // CTaskSimpleGoToPointFine::SetTargetPos(CVector)
    {"_ZN24CTaskSimpleGoToPointFine12SetMoveRatioEf", "_ZTV24CTaskSimpleGoToPointFine", "F", 0}, // CTaskSimpleGoToPointFine::SetMoveRatio(float)
    {"_ZN23CTaskComplexTrackEntity12SetOffsetPosE7CVector", "_ZTV23CTaskComplexTrackEntity", "V", 0}, // CTaskComplexTrackEntity::SetOffsetPos(CVector)
    {"_ZN23CTaskComplexTrackEntity17GetDistToTargetSqEv", "_ZTV23CTaskComplexTrackEntity", "", 4}, // CTaskComplexTrackEntity::GetDistToTargetSq()
    {"_ZN22CTaskGangHassleVehicle16CalcTargetOffsetEv", "_ZTV22CTaskGangHassleVehicle", "", 0}, // CTaskGangHassleVehicle::CalcTargetOffset()
    {"_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_", "", "pp", 1}, // CTaskComplexProstituteSolicit::IsTaskValid(CPed*, CPed*)
    {"_ZN29CTaskComplexProstituteSolicit24GetRidOfPlayerProstituteEv", "", "", 1}, // CTaskComplexProstituteSolicit::GetRidOfPlayerProstitute()
    {"_ZNK34CTaskComplexGoToPointAndStandStill15SelectMoveStateEP20CTaskSimpleGoToPointP4CPedff", "_ZTV34CTaskComplexGoToPointAndStandStill", "tpFF", 0}, // CTaskComplexGoToPointAndStandStill::SelectMoveState(CTaskSimpleGoToPoint*, CPed*, float, float) const
    {"_ZN39CTaskComplexGoToPointAndStandStillTimed9StopTimerEPK6CEvent", "_ZTV39CTaskComplexGoToPointAndStandStillTimed", "n", 0}, // CTaskComplexGoToPointAndStandStillTimed::StopTimer(CEvent const*)
    {"_ZN28CTaskComplexFollowPointRoute8SetRouteERK11CPointRouteffb", "_ZTV28CTaskComplexFollowPointRoute", "rFFB", 0}, // CTaskComplexFollowPointRoute::SetRoute(CPointRoute const&, float, float, bool)
    {"_ZN28CTaskComplexFollowPointRoute14GetSubTaskTypeEv", "_ZTV28CTaskComplexFollowPointRoute", "", 0}, // CTaskComplexFollowPointRoute::GetSubTaskType()
    {"_ZN28CTaskComplexFollowPointRoute16CalcGoToTaskTypeEP4CPedi", "_ZTV28CTaskComplexFollowPointRoute", "pI", 0}, // CTaskComplexFollowPointRoute::CalcGoToTaskType(CPed*, int)
    {"_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb", "_ZTV28CTaskComplexFollowPointRoute", "pB", 4}, // CTaskComplexFollowPointRoute::CalcBlendRatio(CPed*, bool)
    {"_ZN27CTaskComplexFollowNodeRoute9StopTimerEPK6CEvent", "_ZTV27CTaskComplexFollowNodeRoute", "n", 0}, // CTaskComplexFollowNodeRoute::StopTimer(CEvent const*)
    {"_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7CVectorfffb", "_ZTV27CTaskComplexFollowNodeRoute", "pxFFFB", 0}, // CTaskComplexFollowNodeRoute::SetTarget(CPed const*, CVector const&, float, float, float, bool)
    {"_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv", "_ZTV27CTaskComplexFollowNodeRoute", "", 0}, // CTaskComplexFollowNodeRoute::ComputeRoute()
    {"_ZN27CTaskComplexFollowNodeRoute12GetRouteSizeEv", "_ZTV27CTaskComplexFollowNodeRoute", "", 0}, // CTaskComplexFollowNodeRoute::GetRouteSize()
    {"_ZN27CTaskComplexFollowNodeRoute16CalcGoToTaskTypeEP4CPedi", "_ZTV27CTaskComplexFollowNodeRoute", "pI", 0}, // CTaskComplexFollowNodeRoute::CalcGoToTaskType(CPed*, int)
    {"_ZN27CTaskComplexFollowNodeRoute14GetSubTaskTypeEibRK11CPointRoute", "", "IBr", 1}, // CTaskComplexFollowNodeRoute::GetSubTaskType(int, bool, CPointRoute const&)
    {"_ZN27CTaskComplexFollowNodeRoute14CalcBlendRatioEP4CPedb", "_ZTV27CTaskComplexFollowNodeRoute", "pB", 4}, // CTaskComplexFollowNodeRoute::CalcBlendRatio(CPed*, bool)
    {"_ZNK27CTaskComplexFollowNodeRoute18CanGoStraightThereERK4CPedRK7CVectorS5_f", "_ZTV27CTaskComplexFollowNodeRoute", "pxxF", 0}, // CTaskComplexFollowNodeRoute::CanGoStraightThere(CPed const&, CVector const&, CVector const&, float) const
    {"_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed", "_ZTV18CTaskComplexWander", "p", 0}, // CTaskComplexWander::GetWanderTaskByPedType(CPed const&)
    {"_ZN18CTaskComplexWander22GetWanderTaskByPedTypeEi", "_ZTV18CTaskComplexWander", "I", 0}, // CTaskComplexWander::GetWanderTaskByPedType(int)
    {"_ZN18CTaskComplexWander6SetDirEi", "_ZTV18CTaskComplexWander", "I", 0}, // CTaskComplexWander::SetDir(int)
    {"_ZN18CTaskComplexWander12ContinueFromERKS_", "_ZTV18CTaskComplexWander", "t", 0}, // CTaskComplexWander::ContinueFrom(CTaskComplexWander const&)
    {"_ZNK18CTaskComplexWander16ComputeTargetPosEPK4CPedR7CVectorRK12CNodeAddress", "_ZTV18CTaskComplexWander", "pxd", 0}, // CTaskComplexWander::ComputeTargetPos(CPed const*, CVector&, CNodeAddress const&) const
    {"_ZNK18CTaskComplexWander10ValidNodesEv", "_ZTV18CTaskComplexWander", "", 0}, // CTaskComplexWander::ValidNodes() const
    {"_ZNK18CTaskComplexWander18ScanForBlockedNodeEP4CPedRK12CNodeAddress", "_ZTV18CTaskComplexWander", "pd", 0}, // CTaskComplexWander::ScanForBlockedNode(CPed*, CNodeAddress const&) const
    {"_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity", "_ZTV18CTaskComplexWander", "xe", 0}, // CTaskComplexWander::ScanForBlockedNode(CVector const&, CEntity const*) const
    {"_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh", "_ZTV18CTaskComplexWander", "pIddy", 0}, // CTaskComplexWander::UpdatePathNodes(CPed const*, unsigned char, CNodeAddress&, CNodeAddress&, unsigned char&)
    {"_ZN22CTaskComplexWanderGang11CanJoinGangEv", "_ZTV22CTaskComplexWanderGang", "", 0}, // CTaskComplexWanderGang::CanJoinGang()
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "p", 0}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeDetourTarget(CPed const&)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering18NearbyPedsInSphereERK4CPedRK10CColSpherePPS0_S7_", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "pcPP", 0}, // CTaskComplexAvoidOtherPedWhileWandering::NearbyPedsInSphere(CPed const&, CColSphere const&, CPed**, CPed**)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering13ComputeSphereER10CColSpherePP4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "cP", 0}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeSphere(CColSphere&, CPed**)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering18ComputeAvoidSphereERK4CPedR10CColSphere", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "pc", 0}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeAvoidSphere(CPed const&, CColSphere&)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPedR10CColSphere", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "pc", 0}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeDetourTarget(CPed const&, CColSphere&)
    {"_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPed", "_ZTV23CTaskComplexAvoidEntity", "p", 0}, // CTaskComplexAvoidEntity::ComputeDetourTarget(CPed const&)
    {"_ZN23CTaskComplexAvoidEntity22NearbyEntitiesInSphereERK4CPedRK10CColSpherePP7CEntityS8_", "_ZTV23CTaskComplexAvoidEntity", "pcEE", 0}, // CTaskComplexAvoidEntity::NearbyEntitiesInSphere(CPed const&, CColSphere const&, CEntity**, CEntity**)
    {"_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity", "_ZTV23CTaskComplexAvoidEntity", "cE", 0}, // CTaskComplexAvoidEntity::ComputeSphere(CColSphere&, CEntity**)
    {"_ZN23CTaskComplexAvoidEntity18ComputeAvoidSphereERK4CPedR10CColSphere", "_ZTV23CTaskComplexAvoidEntity", "pc", 0}, // CTaskComplexAvoidEntity::ComputeAvoidSphere(CPed const&, CColSphere&)
    {"_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPedRK10CColSphere", "_ZTV23CTaskComplexAvoidEntity", "pc", 0}, // CTaskComplexAvoidEntity::ComputeDetourTarget(CPed const&, CColSphere const&)
    {"_ZNK26CTaskComplexWanderStandard8WillChatERK4CPedS2_", "_ZTV26CTaskComplexWanderStandard", "pp", 0}, // CTaskComplexWanderStandard::WillChat(CPed const&, CPed const&) const
    {"_ZN26CTaskComplexWanderStandard15SetNextScanTimeEi", "_ZTV26CTaskComplexWanderStandard", "I", 0}, // CTaskComplexWanderStandard::SetNextScanTime(int)
    {"_ZN29CTaskComplexFollowPatrolRoute8SetRouteERK12CPatrolRouteffb", "_ZTV29CTaskComplexFollowPatrolRoute", "rFFB", 0}, // CTaskComplexFollowPatrolRoute::SetRoute(CPatrolRoute const&, float, float, bool)
    {"_ZN29CTaskComplexFollowPatrolRoute14GetSubTaskTypeEv", "_ZTV29CTaskComplexFollowPatrolRoute", "", 0}, // CTaskComplexFollowPatrolRoute::GetSubTaskType()
    {"_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi", "_ZTV22CTaskInteriorBeInHouse", "py", 0}, // CTaskInteriorBeInHouse::GetInfoForPedToUse(CPed*, int*)
    {"_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi", "_ZTV23CTaskInteriorBeInOffice", "y", 0}, // CTaskInteriorBeInOffice::GetInfoForPedToUse(int*)
    {"_ZN23CTaskInteriorSitInChair12FinishAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskInteriorSitInChair::FinishAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN21CTaskInteriorLieInBed12FinishAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskInteriorLieInBed::FinishAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN22CTaskInteriorSitAtDesk12FinishAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskInteriorSitAtDesk::FinishAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf", "_ZTV22CTaskInteriorSitAtDesk", "pF", 0}, // CTaskInteriorSitAtDesk::StartRandomLoopAnim(CPed*, float)
    {"_ZN24CTaskComplexFallAndGetUp11SetDownTimeEi", "_ZTV24CTaskComplexFallAndGetUp", "I", 0}, // CTaskComplexFallAndGetUp::SetDownTime(int)
    {"_ZNK24CTaskComplexFallAndGetUp9IsFallingEv", "_ZTV24CTaskComplexFallAndGetUp", "", 0}, // CTaskComplexFallAndGetUp::IsFalling() const
    {"_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb", "", "pxzyB", 1}, // CTaskSimpleClimb::TestForClimb(CPed*, CVector&, float&, unsigned char&, bool)
    {"_ZN15CTaskSimpleLand15RightFootLandedEv", "_ZTV15CTaskSimpleLand", "", 0}, // CTaskSimpleLand::RightFootLanded()
    {"_ZN15CTaskSimpleLand14LeftFootLandedEv", "_ZTV15CTaskSimpleLand", "", 0}, // CTaskSimpleLand::LeftFootLanded()
    {"_ZN23CTaskComplexFallToDeath8CalcFallEP4CPedRiRb", "", "pyy", 1}, // CTaskComplexFallToDeath::CalcFall(CPed*, int&, bool&)
    {"_ZN16CTaskSimpleClimb8ShutdownEv", "", "", 1}, // CTaskSimpleClimb::Shutdown()
    {"_ZN16CTaskSimpleClimb12TestForVaultEP4CPedR7CVectorf", "_ZTV16CTaskSimpleClimb", "pxF", 0}, // CTaskSimpleClimb::TestForVault(CPed*, CVector&, float)
    {"_ZN16CTaskSimpleClimb14TestForStandUpEP4CPedR7CVectorf", "_ZTV16CTaskSimpleClimb", "pxF", 0}, // CTaskSimpleClimb::TestForStandUp(CPed*, CVector&, float)
    {"_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector", "_ZTV16CTaskSimpleClimb", "px", 0}, // CTaskSimpleClimb::GetCameraTargetPos(CPed*, CVector&)
    {"_ZN16CTaskSimpleClimb22GetCameraStickModifierEP4CPedRfS2_S2_S2_", "_ZTV16CTaskSimpleClimb", "pzzzz", 0}, // CTaskSimpleClimb::GetCameraStickModifier(CPed*, float&, float&, float&, float&)
    {"_ZN16CTaskSimpleClimb10ScanToGrabEP4CPedR7CVectorRfRhbbbPS2_", "", "pxzyBBBx", 1}, // CTaskSimpleClimb::ScanToGrab(CPed*, CVector&, float&, unsigned char&, bool, bool, bool, CVector*)
    {"_ZN16CTaskSimpleClimb14CreateColModelEv", "", "", 1}, // CTaskSimpleClimb::CreateColModel()
    {"_ZN16CTaskSimpleClimb20ScanToGrabSectorListER8CPtrListP4CPedR7CVectorRfRhbbb", "", "lpxzyBBB", 1}, // CTaskSimpleClimb::ScanToGrabSectorList(CPtrList&, CPed*, CVector&, float&, unsigned char&, bool, bool, bool)
    {"_ZN18CTaskSimpleJetPack17StopJetPackEffectEv", "_ZTV18CTaskSimpleJetPack", "", 0}, // CTaskSimpleJetPack::StopJetPackEffect()
    {"_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed", "_ZTV18CTaskSimpleJetPack", "p", 0}, // CTaskSimpleJetPack::ProcessControlInput(CPlayerPed*)
    {"_ZN12CTaskManager7SetTaskEP5CTaskib", "_ZTV12CTaskManager", "tIB", 0}, // CTaskManager::SetTask(CTask*, int, bool)
    {"_ZN12CTaskManager11AddSubTasksEP5CTask", "_ZTV12CTaskManager", "t", 0}, // CTaskManager::AddSubTasks(CTask*)
    {"_ZN12CTaskManager16SetTaskSecondaryEP5CTaski", "_ZTV12CTaskManager", "tI", 0}, // CTaskManager::SetTaskSecondary(CTask*, int)
    {"_ZN12CTaskManager14SetNextSubTaskEP5CTask", "_ZTV12CTaskManager", "t", 0}, // CTaskManager::SetNextSubTask(CTask*)
    {"_ZN12CTaskManager11ManageTasksEv", "_ZTV12CTaskManager", "", 0}, // CTaskManager::ManageTasks()
    {"_ZN12CTaskManager22ParentsControlChildrenEP5CTask", "_ZTV12CTaskManager", "t", 0}, // CTaskManager::ParentsControlChildren(CTask*)
    {"_ZN12CTaskManager5FlushEv", "_ZTV12CTaskManager", "", 0}, // CTaskManager::Flush()
    {"_ZN12CTaskManager16FlushImmediatelyEv", "_ZTV12CTaskManager", "", 0}, // CTaskManager::FlushImmediately()
    {"_ZN19CTaskComplexPartner15GetPartnerStateEv", "_ZTV19CTaskComplexPartner", "", 0}, // CTaskComplexPartner::GetPartnerState()
    {"_ZN19CTaskComplexPartner20SetFirstToTargetFlagEh", "_ZTV19CTaskComplexPartner", "I", 0}, // CTaskComplexPartner::SetFirstToTargetFlag(unsigned char)
    {"_ZN19CTaskComplexPartner12SetTargetPosEP7CVector", "_ZTV19CTaskComplexPartner", "x", 0}, // CTaskComplexPartner::SetTargetPos(CVector*)
    {"_ZN19CTaskComplexPartner19CalcTargetPositionsEP4CPedP7CVectorS3_", "_ZTV19CTaskComplexPartner", "pxx", 0}, // CTaskComplexPartner::CalcTargetPositions(CPed*, CVector*, CVector*)
    {"_ZN19CTaskComplexPartner19StreamRequiredAnimsEv", "_ZTV19CTaskComplexPartner", "", 0}, // CTaskComplexPartner::StreamRequiredAnims()
    {"_ZN19CTaskComplexPartner19RemoveStreamedAnimsEv", "_ZTV19CTaskComplexPartner", "", 0}, // CTaskComplexPartner::RemoveStreamedAnims()
    {"_ZN23CTaskComplexPartnerDeal19StreamRequiredAnimsEv", "_ZTV23CTaskComplexPartnerDeal", "", 0}, // CTaskComplexPartnerDeal::StreamRequiredAnims()
    {"_ZN23CTaskComplexPartnerDeal18GetPartnerSequenceEv", "_ZTV23CTaskComplexPartnerDeal", "", 0}, // CTaskComplexPartnerDeal::GetPartnerSequence()
    {"_ZN24CTaskComplexPartnerGreet19StreamRequiredAnimsEv", "_ZTV24CTaskComplexPartnerGreet", "", 0}, // CTaskComplexPartnerGreet::StreamRequiredAnims()
    {"_ZN24CTaskComplexPartnerGreet18GetPartnerSequenceEv", "_ZTV24CTaskComplexPartnerGreet", "", 0}, // CTaskComplexPartnerGreet::GetPartnerSequence()
    {"_ZN23CTaskComplexPartnerChat18GetPartnerSequenceEv", "_ZTV23CTaskComplexPartnerChat", "", 0}, // CTaskComplexPartnerChat::GetPartnerSequence()
    {"_ZN24CTaskComplexPartnerShove18GetPartnerSequenceEv", "_ZTV24CTaskComplexPartnerShove", "", 0}, // CTaskComplexPartnerShove::GetPartnerSequence()
    {"_Z26CheckForTargetToPutHandsUpP10CPlayerPedP4CPed", "", "pp", 1}, // CheckForTargetToPutHandsUp(CPlayerPed*, CPed*)
    {"_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 0}, // CTaskSimplePlayerOnFoot::ProcessPlayerWeapon(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 0}, // CTaskSimplePlayerOnFoot::PlayIdleAnimations(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot20PlayerControlFighterEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 0}, // CTaskSimplePlayerOnFoot::PlayerControlFighter(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot24PlayerControlZeldaWeaponEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 0}, // CTaskSimplePlayerOnFoot::PlayerControlZeldaWeapon(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot19PlayerControlDuckedEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 0}, // CTaskSimplePlayerOnFoot::PlayerControlDucked(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb", "_ZTV23CTaskSimplePlayerOnFoot", "pB", 0}, // CTaskSimplePlayerOnFoot::PlayerControlZelda(CPlayerPed*, bool)
    {"_ZN15CTaskSimpleSwim15DestroyFxSystemEv", "_ZTV15CTaskSimpleSwim", "", 0}, // CTaskSimpleSwim::DestroyFxSystem()
    {"_ZN15CTaskSimpleSwim19ProcessControlInputEP10CPlayerPed", "_ZTV15CTaskSimpleSwim", "p", 0}, // CTaskSimpleSwim::ProcessControlInput(CPlayerPed*)
    {"_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag", "_ZTV15CTaskSimpleSwim", "pm", 0}, // CTaskSimpleSwim::CreateFxSystem(CPed*, RwMatrixTag*)
    {"_ZN24CTaskComplexKillCriminal22FindNextCriminalToKillEP4CPedb", "_ZTV24CTaskComplexKillCriminal", "pB", 0}, // CTaskComplexKillCriminal::FindNextCriminalToKill(CPed*, bool)
    {"_ZN17CTaskSimpleFacial9GetAnimIdEi", "", "I", 1}, // CTaskSimpleFacial::GetAnimId(int)
    {"_ZN18CTaskComplexFacial10SetRequestEiiii", "_ZTV18CTaskComplexFacial", "IIII", 0}, // CTaskComplexFacial::SetRequest(int, int, int, int)
    {"_ZN18CTaskComplexFacial7StopAllEv", "_ZTV18CTaskComplexFacial", "", 0}, // CTaskComplexFacial::StopAll()
    {"_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb", "_ZTV21CTaskSimpleHoldEntity", "pB", 0}, // CTaskSimpleHoldEntity::DropEntity(CPed*, bool)
    {"_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv", "_ZTV21CTaskSimpleHoldEntity", "", 0}, // CTaskSimpleHoldEntity::ReleaseEntity()
    {"_ZN21CTaskSimpleHoldEntity22FinishAnimHoldEntityCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleHoldEntity::FinishAnimHoldEntityCB(CAnimBlendAssociation*, void*)
    {"_ZN21CTaskSimpleHoldEntity14CanThrowEntityEv", "_ZTV21CTaskSimpleHoldEntity", "", 0}, // CTaskSimpleHoldEntity::CanThrowEntity()
    {"_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId", "_ZTV21CTaskSimpleHoldEntity", "II", 0}, // CTaskSimpleHoldEntity::PlayAnim(AnimationId, AssocGroupId)
    {"_ZN15CTaskSimpleDuck16DeleteDuckAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 1}, // CTaskSimpleDuck::DeleteDuckAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D", "_ZTV15CTaskSimpleDuck", "W", 0}, // CTaskSimpleDuck::ControlDuckMove(CVector2D)
    {"_ZN15CTaskSimpleDuck13ForceStopMoveEv", "_ZTV15CTaskSimpleDuck", "", 0}, // CTaskSimpleDuck::ForceStopMove()
    {"_ZN15CTaskSimpleDuck14StartCountDownEhb", "_ZTV15CTaskSimpleDuck", "IB", 0}, // CTaskSimpleDuck::StartCountDown(unsigned char, bool)
    {"_ZN15CTaskSimpleDuck14SetControlTypeEh", "_ZTV15CTaskSimpleDuck", "I", 0}, // CTaskSimpleDuck::SetControlType(unsigned char)
    {"_ZN15CTaskSimpleDuck12SetDuckTimerEt", "_ZTV15CTaskSimpleDuck", "I", 0}, // CTaskSimpleDuck::SetDuckTimer(unsigned short)
    {"_ZNK35CTaskSimpleAffectSecondaryBehaviour5CloneEv", "_ZTV35CTaskSimpleAffectSecondaryBehaviour", "", 0}, // CTaskSimpleAffectSecondaryBehaviour::Clone() const
    {"_ZNK32CEntitySeekPosCalculatorXYOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV32CEntitySeekPosCalculatorXYOffset", "pex", 0}, // CEntitySeekPosCalculatorXYOffset::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK41CEntitySeekPosCalculatorRadiusAngleOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV41CEntitySeekPosCalculatorRadiusAngleOffset", "pex", 0}, // CEntitySeekPosCalculatorRadiusAngleOffset::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV33CEntitySeekPosCalculatorVehicleId", "pex", 0}, // CEntitySeekPosCalculatorVehicleId::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV37CEntitySeekPosCalculatorEntitySurface", "pex", 0}, // CEntitySeekPosCalculatorEntitySurface::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK32CEntitySeekPosCalculatorFixedPos20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV32CEntitySeekPosCalculatorFixedPos", "pex", 0}, // CEntitySeekPosCalculatorFixedPos::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZN30CTaskComplexInvestigateDeadPed16ComputeTargetPosEP4CPedR7CVector", "_ZTV30CTaskComplexInvestigateDeadPed", "px", 0}, // CTaskComplexInvestigateDeadPed::ComputeTargetPos(CPed*, CVector&)
    {"_ZN8CPedList27BuildListFromGroup_NoLeaderEP19CPedGroupMembership", "_ZTV8CPedList", "g", 0}, // CPedList::BuildListFromGroup_NoLeader(CPedGroupMembership*)
    {"_ZN8CPedList36BuildListFromGroup_NotInCar_NoLeaderEP19CPedGroupMembership", "_ZTV8CPedList", "g", 0}, // CPedList::BuildListFromGroup_NotInCar_NoLeader(CPedGroupMembership*)
    {"_ZN8CPedList24BuildListOfPedsOfPedTypeEi", "_ZTV8CPedList", "I", 0}, // CPedList::BuildListOfPedsOfPedType(int)
    {"_ZN8CPedList26RemovePedsAttackingPedTypeEi", "_ZTV8CPedList", "I", 0}, // CPedList::RemovePedsAttackingPedType(int)
    {"_ZN8CPedList19ExtractPedsWithGunsERS_", "_ZTV8CPedList", "l", 0}, // CPedList::ExtractPedsWithGuns(CPedList&)
    {"_ZN10CFormation26GenerateGatherDestinationsEP8CPedListP4CPed", "", "lp", 1}, // CFormation::GenerateGatherDestinations(CPedList*, CPed*)
    {"_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle", "", "le", 1}, // CFormation::GenerateGatherDestinations_AroundCar(CPedList*, CVehicle*)
    {"_ZN10CFormation22DistributeDestinationsEP8CPedList", "", "l", 1}, // CFormation::DistributeDestinations(CPedList*)
    {"_ZN10CFormation34DistributeDestinations_CoverPointsEP8CPedList7CVector", "", "lV", 1}, // CFormation::DistributeDestinations_CoverPoints(CPedList*, CVector)
    {"_ZN10CFormation35DistributeDestinations_PedsToAttackEP8CPedList", "", "l", 1}, // CFormation::DistributeDestinations_PedsToAttack(CPedList*)
    {"_ZN10CFormation15FindCoverPointsE7CVectorf", "", "VF", 1}, // CFormation::FindCoverPoints(CVector, float)
    {"_ZN10CFormation24FindCoverPointsBehindBoxEP10CPointList7CVectorP7CMatrixPKS2_S6_S6_f", "", "lVmxxxF", 1}, // CFormation::FindCoverPointsBehindBox(CPointList*, CVector, CMatrix*, CVector const*, CVector const*, CVector const*, float)
    {"_Z14TaskIsFightingi", "", "I", 1}, // TaskIsFighting(int)
    {"_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence", "_ZTV24CTaskAllocatorKillOnFoot", "i", 0}, // CTaskAllocatorKillOnFoot::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN20CTaskAllocatorAttack13TargetIsArmedEv", "_ZTV20CTaskAllocatorAttack", "", 0}, // CTaskAllocatorAttack::TargetIsArmed()
    {"_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence", "_ZTV20CTaskAllocatorAttack", "i", 0}, // CTaskAllocatorAttack::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence", "_ZTV20CTaskAllocatorAttack", "i", 0}, // CTaskAllocatorAttack::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN21CTaskAllocatorRetreat13AllocateTasksEP21CPedGroupIntelligence", "_ZTV21CTaskAllocatorRetreat", "i", 0}, // CTaskAllocatorRetreat::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii", "_ZTV33CTaskAllocatorPlayerCommandAttack", "pII", 2}, // CTaskAllocatorPlayerCommandAttack::CTaskAllocatorPlayerCommandAttack(CPed*, int, int)
    {"_ZN33CTaskAllocatorPlayerCommandAttackC2EP4CPedii", "_ZTV33CTaskAllocatorPlayerCommandAttack", "pII", 2}, // CTaskAllocatorPlayerCommandAttack::CTaskAllocatorPlayerCommandAttack(CPed*, int, int)
    {"_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence", "_ZTV33CTaskAllocatorPlayerCommandAttack", "i", 0}, // CTaskAllocatorPlayerCommandAttack::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence", "_ZTV33CTaskAllocatorPlayerCommandAttack", "i", 0}, // CTaskAllocatorPlayerCommandAttack::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN34CTaskAllocatorPlayerCommandRetreat13AllocateTasksEP21CPedGroupIntelligence", "_ZTV34CTaskAllocatorPlayerCommandRetreat", "i", 0}, // CTaskAllocatorPlayerCommandRetreat::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence", "_ZTV30CTaskAllocatorKillThreatsBasic", "i", 0}, // CTaskAllocatorKillThreatsBasic::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence", "_ZTV30CTaskAllocatorKillThreatsBasic", "i", 0}, // CTaskAllocatorKillThreatsBasic::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN30CTaskAllocatorKillThreatsBasic18ComputeClosestPedsER9CPedGroupS1_PP4CPed", "", "ggP", 1}, // CTaskAllocatorKillThreatsBasic::ComputeClosestPeds(CPedGroup&, CPedGroup&, CPed**)
    {"_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence", "_ZTV41CTaskAllocatorKillThreatsBasicRandomGroup", "i", 0}, // CTaskAllocatorKillThreatsBasicRandomGroup::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence", "_ZTV32CTaskAllocatorKillThreatsDriveby", "i", 0}, // CTaskAllocatorKillThreatsDriveby::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence", "_ZTV32CTaskAllocatorKillThreatsDriveby", "i", 0}, // CTaskAllocatorKillThreatsDriveby::AllocateTasks(CPedGroupIntelligence*)
};

} // namespace

DT_TEST(tasks_wave11, tasks_w11_0,
    "_ZNK17CTaskComplexBeCop5CloneEv",
    "_ZN6CCover4InitEv",
    "_ZN6CCover6UpdateEv",
    "_ZN6CCover13AddCoverPointEiP7CEntityP7CVectorah",
    "_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding",
    "_ZN6CCover30RemoveCoverPointsForThisEntityEP7CEntity",
    "_ZN6CCover30FindCoverPointsForThisBuildingEP9CBuilding",
    "_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 0; i < 8; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_1,
    "_ZN6CCover24FindAndReserveCoverPointEP4CPedR7CVectorb",
    "_ZN11CCoverPoint23CanAccomodateAnotherPedEv",
    "_ZN6CCover25FindCoordinatesCoverPointEP11CCoverPointP4CPedR7CVectorS5_",
    "_ZN6CCover31DoesCoverPointStillProvideCoverEP11CCoverPoint7CVector",
    "_Z29GetPlayerRelationshipRecorderv",
    "_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv",
    "_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed",
    "_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 8; i < 16; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_2,
    "_ZN16CTaskSimpleFight9StartAnimEP4CPedi",
    "_ZN16CTaskSimpleFight11FightStrikeEP4CPedR7CVector",
    "_ZN16CTaskSimpleFight12ControlFightEP7CEntitya",
    "_ZNK16CTaskSimpleFight8GetRangeEv",
    "_ZN16CTaskSimpleFight18BeHitWhileBlockingEP4CPedS1_aa",
    "_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s",
    "_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh",
    "_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 16; i < 24; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_3,
    "_ZN16CTaskSimpleFight13FightSetUpColEf",
    "_ZN16CTaskSimpleFight12GetComboTypeEPc",
    "_ZN17CTaskSimpleUseGun5ResetEP4CPedP7CEntity7CVectoras",
    "_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf",
    "_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya",
    "_ZN17CTaskSimpleUseGun23PlayerPassiveControlGunEv",
    "_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D",
    "_ZN17CTaskSimpleUseGun7FireGunEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 24; i < 32; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_4,
    "_ZN17CTaskSimpleUseGun14StartCountDownEhb",
    "_ZN17CTaskSimpleUseGun17RequirePistolWhipEP4CPedP7CEntity",
    "_ZN21CTaskSimpleGunControl16ChangeFiringTaskEaP7CEntityP7CVectorS3_",
    "_ZN26CTaskSimpleThrowProjectile12ControlThrowEbP7CEntityP7CVector",
    "_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h",
    "_ZN22CTaskSimpleGangDriveBy25LineOfSightClearForAttackEP4CPedR7CVector",
    "_ZNK26CTaskComplexKillAllThreats16GetNextThreatPedER4CPed",
    "_ZNK30CTaskComplexKillPedGroupOnFoot28ComputeNearestLivingGroupPedERK4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 32; i < 40; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_5,
    "_ZNK36CTaskComplexSeekCoverUntilTargetDead12GetTargetPedEv",
    "_ZN14CTaskSimpleDie15FinishAnimDieCBEP21CAnimBlendAssociationPv",
    "_ZNK20CTaskComplexDieInCar28PreparePedVehicleForPedDeathEP8CVehicle",
    "_ZN18CTaskSimpleSitIdle8SetTimerEi",
    "_ZN20CTaskComplexSunbathe23ShouldLoadSunbatheAnimsEv",
    "_ZN20CTaskComplexSunbathe11CanSunbatheEv",
    "_ZN14CTaskSequences4SaveEv",
    "_ZN14CTaskSequences4LoadEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 40; i < 48; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_6,
    "_ZN14CTaskSequences4InitEv",
    "_ZN14CTaskSequences18CleanUpForShutdownEv",
    "_ZN14CTaskSequences16GetAvailableSlotEh",
    "_ZN30CTaskComplexUsePairedAttractor14SetPartnershipEP4CPedbPK19CScriptedEffectPair",
    "_ZN30CTaskComplexUsePairedAttractor16ClearPartnershipEv",
    "_ZN18CTaskComplexOnFire17ComputeFireDamageEP4CPedR18CPedDamageResponse",
    "_ZNK20CTaskSimpleIKManager5CloneEv",
    "_ZN20CTaskSimpleIKManager14AddIKChainTaskEP18CTaskSimpleIKChaini") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 48; i < 56; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_7,
    "_ZN20CTaskSimpleIKManager17RemoveIKChainTaskEi",
    "_ZN20CTaskSimpleIKManager8BlendOutEii",
    "_ZN18CTaskSimpleIKChain8BlendOutEi",
    "_ZN20CTaskSimpleIKManager11IsSlotEmptyEi",
    "_ZN20CTaskSimpleIKManager13GetTaskAtSlotEi",
    "_ZN18CTaskSimpleIKChain10GetIKChainEv",
    "_ZN19CTaskSimpleIKLookAt16UpdateLookAtInfoEPcP4CPedP7CEntityii5RwV3dhfii",
    "_ZN19CTaskSimpleIKLookAt15GetLookAtEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 56; i < 64; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_8,
    "_ZN19CTaskSimpleIKLookAt15GetLookAtOffsetEv",
    "_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi",
    "_ZN21CTaskSimpleIKPointArm16GetPointAtEntityEv",
    "_ZNK43CTaskComplexUseClosestFreeScriptedAttractor32ComputeClosestFreeScriptedEffectERK4CPed",
    "_ZN23CScriptedBrainTaskStore7SetTaskEP4CPedP5CTask",
    "_ZN23CScriptedBrainTaskStore5ClearEP5CTask",
    "_ZNK23CTaskSimpleTriggerEvent5CloneEv",
    "_ZN20CTaskComplexEnterCar12GetTargetPosEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 64; i < 72; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_9,
    "_ZN20CTaskComplexEnterCar22GetCameraStickModifierEP4CPedfRfS2_S2_S2_",
    "_ZN20CTaskComplexEnterCar21GetCameraAvoidVehicleEv",
    "_ZN20CTaskComplexEnterCar31ComputeTargetDoorOppositeToFlagEv",
    "_ZN33CTaskComplexEnterCarAsDriverTimed9StopTimerEPK6CEvent",
    "_ZN36CTaskComplexEnterCarAsPassengerTimed9StopTimerEPK6CEvent",
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait23GetNextPassengerToLeaveEv",
    "_ZN19CTaskSimpleCarDrive14ProcessBoppingEP4CPedh",
    "_ZN19CTaskSimpleCarDrive9IsBoppingEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 72; i < 80; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_10,
    "_ZN19CTaskSimpleCarDrive11StopBoppingEv",
    "_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv",
    "_ZN19CTaskSimpleCarDrive14GetPedsBopInfoEP4CPedPiS2_",
    "_ZN19CTaskSimpleCarDrive13UpdateBoppingEv",
    "_ZN19CTaskSimpleCarDrive18ProcessHeadBoppingEP4CPedhf",
    "_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf",
    "_ZNK20CTaskComplexCarDrive8SetUpCarEv",
    "_ZNK26CTaskComplexCarDriveWander8SetUpCarEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 80; i < 88; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_11,
    "_ZNK27CTaskComplexCarDriveMission8SetUpCarEv",
    "_ZNK24CTaskComplexDriveToPoint8SetUpCarEv",
    "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi",
    "_ZNK36CTaskComplexGoToCarDoorAndStandStill16IsVehicleInRangeERK4CPed",
    "_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed",
    "_ZNK33CTaskSimpleCarOpenDoorFromOutside13ComputeAnimIDERiS0_",
    "_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv",
    "_ZNK33CTaskSimpleCarCloseDoorFromInside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 88; i < 96; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_12,
    "_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv",
    "_ZN34CTaskSimpleCarCloseDoorFromOutside13ComputeAnimIDERiS0_",
    "_ZN19CTaskSimpleCarGetIn17GetPositionInAnimEv",
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse17IsValidTargetDoorEi",
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse20CheckDoorsFreeOfPedsERK8CVehicleiRbS3_",
    "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector",
    "_ZN20CTaskSimpleCarGetOut13ComputeAnimIDERiS0_",
    "_ZN21CTaskSimpleCarJumpOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 96; i < 104; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_13,
    "_ZN23CTaskSimpleCarSetPedOut25PositionPedOutOfCollisionEP4CPedP8CVehiclei",
    "_ZNK28CTaskSimpleCarSlowDragPedOut13ComputeAnimIDERiS0_",
    "_Z10SayJackingP4CPedS0_P8CVehiclej",
    "_Z9SayJackedP4CPedP8CVehiclej",
    "_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv",
    "_ZNK30CTaskSimpleCarSlowBeDraggedOut13ComputeAnimIDERiS0_",
    "_ZNK21CTaskSimpleCarFallOut13ComputeAnimIDERiS0_",
    "_ZN21CTaskSimpleCarFallOut19FinishAnimFallOutCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 104; i < 112; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_14,
    "_ZN33CTaskComplexGoToBoatSteeringWheel16ComputeTargetPosEv",
    "_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPedRK8CVehicleR7CVectorRibbb",
    "_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector",
    "_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei",
    "_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi",
    "_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicleCollisionModelERK4CPedR8CVehicleRK7CVector",
    "_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib",
    "_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 112; i < 120; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_15,
    "_ZN13CCarEnterExit16IsDriverDoorFlagERK8CVehiclehb",
    "_ZN13CCarEnterExit14IsCarDoorInUseERK8CVehicleii",
    "_ZN13CCarEnterExit14IsCarDoorReadyERK8CVehiclei",
    "_ZN13CCarEnterExit16CarHasDoorToOpenERK8CVehiclei",
    "_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei",
    "_ZN13CCarEnterExit18CarHasOpenableDoorERK8CVehicleiRK4CPed",
    "_ZN13CCarEnterExit23CarHasPartiallyOpenDoorERK8CVehiclei",
    "_ZN13CCarEnterExit12IsPedHealthyERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 120; i < 128; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_16,
    "_ZN13CCarEnterExit22IsCarQuickJackPossibleERK8CVehicleiRK4CPed",
    "_ZN13CCarEnterExit21ComputeQuickJackedPedERK8CVehiclei",
    "_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed",
    "_ZN13CCarEnterExit18IsClearToDriveAwayERK8CVehicle",
    "_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed",
    "_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei",
    "_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask",
    "_ZN13CCarEnterExit34MakeUndraggedPassengerPedsLeaveCarERK8CVehiclePK4CPedS5_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 128; i < 136; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_17,
    "_ZN13CCarEnterExit30MakeUndraggedDriverPedLeaveCarERK8CVehicleRK4CPed",
    "_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed",
    "_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed",
    "_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb",
    "_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv",
    "_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation",
    "_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation",
    "_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 136; i < 144; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_18,
    "_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib",
    "_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib",
    "_ZNK23CTaskComplexEvasiveStep20ComputeTargetHeadingEv",
    "_ZNK31CTaskComplexEvasiveDiveAndGetUp20ComputeTargetHeadingEv",
    "_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle",
    "_ZNK25CTaskSimpleKillPedWithCar16SetPlayerPadJoltEv",
    "_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei",
    "_ZNK24CTaskComplexWalkRoundCar12GoingForDoorEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 144; i < 152; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_19,
    "_ZNK36CTaskComplexWalkRoundBuildingAttempt14ComputeMoveDirERK4CPedR7CVector",
    "_ZNK36CTaskComplexWalkRoundBuildingAttempt18AddNormalToMoveDirER7CVector",
    "_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed",
    "_ZN36CTaskComplexWalkRoundBuildingAttempt16ComputeCrapRouteERK4CPed",
    "_ZNK24CTaskComplexEvasiveCower20ComputeTargetHeadingEv",
    "_ZN25CTaskComplexWalkRoundFire19ComputeDetourTargetERK4CPedR7CVector",
    "_ZN18CTaskSimpleGiveCPR19FinishGiveCPRAnimCBEP21CAnimBlendAssociationPv",
    "_ZNK25CTaskComplexTreatAccident14ComputeHeadingERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 152; i < 160; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_20,
    "_ZN32CTaskComplexMedicTreatInjuredPed23CalcTargetPosWithOffsetEP4CPedS1_",
    "_ZN32CTaskComplexMedicTreatInjuredPed18GetNearestAccidentERK7CVector",
    "_ZN32CTaskComplexMedicTreatInjuredPed30CreateDealWithNextAccidentTaskEP4CPedP9CAccident",
    "_ZN32CTaskComplexMedicTreatInjuredPed31GetNearestAccidentExceptThisOneERK7CVectorP9CAccident",
    "_ZNK26CTaskComplexPresentIDToCop20ComputeTargetHeadingERK4CPed",
    "_ZN21CTaskComplexFleePoint15SetFleePositionERK7CVectorfb",
    "_ZN26CTaskComplexSmartFleePoint15SetFleePositionERK7CVectorfb",
    "_ZN22CTaskComplexGangLeader19ShouldLoadGangAnimsEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 160; i < 168; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_21,
    "_ZN22CTaskComplexGangLeader15TryToPassObjectEP4CPedP9CPedGroup",
    "_ZN22CTaskComplexGangLeader24GetRandomGangAmbientAnimEP4CPedP7CEntity",
    "_ZN22CTaskComplexGangLeader17DoGangAbuseSpeechEP4CPedS1_",
    "_ZN22CTaskComplexGangLeader18DoGangAttackSpeechEP4CPedS1_",
    "_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf",
    "_ZN24CTaskComplexGangFollowerC2EP9CPedGroupP4CPedh7CVectorf",
    "_ZNK24CTaskComplexGangFollower5CloneEv",
    "_ZN24CTaskComplexGangFollower23CalculateOffsetPositionER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 168; i < 176; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_22,
    "_ZN24CTaskComplexGangFollower15SetFollowLeaderEh",
    "_ZN24CTaskSimpleGoToPointFine9BaseRatioE10eMoveState",
    "_ZN24CTaskSimpleGoToPointFine12SetTargetPosE7CVector",
    "_ZN24CTaskSimpleGoToPointFine12SetMoveRatioEf",
    "_ZN23CTaskComplexTrackEntity12SetOffsetPosE7CVector",
    "_ZN23CTaskComplexTrackEntity17GetDistToTargetSqEv",
    "_ZN22CTaskGangHassleVehicle16CalcTargetOffsetEv",
    "_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 176; i < 184; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_23,
    "_ZN29CTaskComplexProstituteSolicit24GetRidOfPlayerProstituteEv",
    "_ZNK34CTaskComplexGoToPointAndStandStill15SelectMoveStateEP20CTaskSimpleGoToPointP4CPedff",
    "_ZN39CTaskComplexGoToPointAndStandStillTimed9StopTimerEPK6CEvent",
    "_ZN28CTaskComplexFollowPointRoute8SetRouteERK11CPointRouteffb",
    "_ZN28CTaskComplexFollowPointRoute14GetSubTaskTypeEv",
    "_ZN28CTaskComplexFollowPointRoute16CalcGoToTaskTypeEP4CPedi",
    "_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb",
    "_ZN27CTaskComplexFollowNodeRoute9StopTimerEPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 184; i < 192; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_24,
    "_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7CVectorfffb",
    "_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv",
    "_ZN27CTaskComplexFollowNodeRoute12GetRouteSizeEv",
    "_ZN27CTaskComplexFollowNodeRoute16CalcGoToTaskTypeEP4CPedi",
    "_ZN27CTaskComplexFollowNodeRoute14GetSubTaskTypeEibRK11CPointRoute",
    "_ZN27CTaskComplexFollowNodeRoute14CalcBlendRatioEP4CPedb",
    "_ZNK27CTaskComplexFollowNodeRoute18CanGoStraightThereERK4CPedRK7CVectorS5_f",
    "_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 192; i < 200; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_25,
    "_ZN18CTaskComplexWander22GetWanderTaskByPedTypeEi",
    "_ZN18CTaskComplexWander6SetDirEi",
    "_ZN18CTaskComplexWander12ContinueFromERKS_",
    "_ZNK18CTaskComplexWander16ComputeTargetPosEPK4CPedR7CVectorRK12CNodeAddress",
    "_ZNK18CTaskComplexWander10ValidNodesEv",
    "_ZNK18CTaskComplexWander18ScanForBlockedNodeEP4CPedRK12CNodeAddress",
    "_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity",
    "_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 200; i < 208; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_26,
    "_ZN22CTaskComplexWanderGang11CanJoinGangEv",
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPed",
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering18NearbyPedsInSphereERK4CPedRK10CColSpherePPS0_S7_",
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering13ComputeSphereER10CColSpherePP4CPed",
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering18ComputeAvoidSphereERK4CPedR10CColSphere",
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPedR10CColSphere",
    "_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPed",
    "_ZN23CTaskComplexAvoidEntity22NearbyEntitiesInSphereERK4CPedRK10CColSpherePP7CEntityS8_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 208; i < 216; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_27,
    "_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity",
    "_ZN23CTaskComplexAvoidEntity18ComputeAvoidSphereERK4CPedR10CColSphere",
    "_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPedRK10CColSphere",
    "_ZNK26CTaskComplexWanderStandard8WillChatERK4CPedS2_",
    "_ZN26CTaskComplexWanderStandard15SetNextScanTimeEi",
    "_ZN29CTaskComplexFollowPatrolRoute8SetRouteERK12CPatrolRouteffb",
    "_ZN29CTaskComplexFollowPatrolRoute14GetSubTaskTypeEv",
    "_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 216; i < 224; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_28,
    "_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi",
    "_ZN23CTaskInteriorSitInChair12FinishAnimCBEP21CAnimBlendAssociationPv",
    "_ZN21CTaskInteriorLieInBed12FinishAnimCBEP21CAnimBlendAssociationPv",
    "_ZN22CTaskInteriorSitAtDesk12FinishAnimCBEP21CAnimBlendAssociationPv",
    "_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf",
    "_ZN24CTaskComplexFallAndGetUp11SetDownTimeEi",
    "_ZNK24CTaskComplexFallAndGetUp9IsFallingEv",
    "_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 224; i < 232; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_29,
    "_ZN15CTaskSimpleLand15RightFootLandedEv",
    "_ZN15CTaskSimpleLand14LeftFootLandedEv",
    "_ZN23CTaskComplexFallToDeath8CalcFallEP4CPedRiRb",
    "_ZN16CTaskSimpleClimb8ShutdownEv",
    "_ZN16CTaskSimpleClimb12TestForVaultEP4CPedR7CVectorf",
    "_ZN16CTaskSimpleClimb14TestForStandUpEP4CPedR7CVectorf",
    "_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector",
    "_ZN16CTaskSimpleClimb22GetCameraStickModifierEP4CPedRfS2_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 232; i < 240; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_30,
    "_ZN16CTaskSimpleClimb10ScanToGrabEP4CPedR7CVectorRfRhbbbPS2_",
    "_ZN16CTaskSimpleClimb14CreateColModelEv",
    "_ZN16CTaskSimpleClimb20ScanToGrabSectorListER8CPtrListP4CPedR7CVectorRfRhbbb",
    "_ZN18CTaskSimpleJetPack17StopJetPackEffectEv",
    "_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed",
    "_ZN12CTaskManager7SetTaskEP5CTaskib",
    "_ZN12CTaskManager11AddSubTasksEP5CTask",
    "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 240; i < 248; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_31,
    "_ZN12CTaskManager14SetNextSubTaskEP5CTask",
    "_ZN12CTaskManager11ManageTasksEv",
    "_ZN12CTaskManager22ParentsControlChildrenEP5CTask",
    "_ZN12CTaskManager5FlushEv",
    "_ZN12CTaskManager16FlushImmediatelyEv",
    "_ZN19CTaskComplexPartner15GetPartnerStateEv",
    "_ZN19CTaskComplexPartner20SetFirstToTargetFlagEh",
    "_ZN19CTaskComplexPartner12SetTargetPosEP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 248; i < 256; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_32,
    "_ZN19CTaskComplexPartner19CalcTargetPositionsEP4CPedP7CVectorS3_",
    "_ZN19CTaskComplexPartner19StreamRequiredAnimsEv",
    "_ZN19CTaskComplexPartner19RemoveStreamedAnimsEv",
    "_ZN23CTaskComplexPartnerDeal19StreamRequiredAnimsEv",
    "_ZN23CTaskComplexPartnerDeal18GetPartnerSequenceEv",
    "_ZN24CTaskComplexPartnerGreet19StreamRequiredAnimsEv",
    "_ZN24CTaskComplexPartnerGreet18GetPartnerSequenceEv",
    "_ZN23CTaskComplexPartnerChat18GetPartnerSequenceEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 256; i < 264; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_33,
    "_ZN24CTaskComplexPartnerShove18GetPartnerSequenceEv",
    "_Z26CheckForTargetToPutHandsUpP10CPlayerPedP4CPed",
    "_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed",
    "_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed",
    "_ZN23CTaskSimplePlayerOnFoot20PlayerControlFighterEP10CPlayerPed",
    "_ZN23CTaskSimplePlayerOnFoot24PlayerControlZeldaWeaponEP10CPlayerPed",
    "_ZN23CTaskSimplePlayerOnFoot19PlayerControlDuckedEP10CPlayerPed",
    "_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 264; i < 272; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_34,
    "_ZN15CTaskSimpleSwim15DestroyFxSystemEv",
    "_ZN15CTaskSimpleSwim19ProcessControlInputEP10CPlayerPed",
    "_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag",
    "_ZN24CTaskComplexKillCriminal22FindNextCriminalToKillEP4CPedb",
    "_ZN17CTaskSimpleFacial9GetAnimIdEi",
    "_ZN18CTaskComplexFacial10SetRequestEiiii",
    "_ZN18CTaskComplexFacial7StopAllEv",
    "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 272; i < 280; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_35,
    "_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv",
    "_ZN21CTaskSimpleHoldEntity22FinishAnimHoldEntityCBEP21CAnimBlendAssociationPv",
    "_ZN21CTaskSimpleHoldEntity14CanThrowEntityEv",
    "_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId",
    "_ZN15CTaskSimpleDuck16DeleteDuckAnimCBEP21CAnimBlendAssociationPv",
    "_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D",
    "_ZN15CTaskSimpleDuck13ForceStopMoveEv",
    "_ZN15CTaskSimpleDuck14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 280; i < 288; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_36,
    "_ZN15CTaskSimpleDuck14SetControlTypeEh",
    "_ZN15CTaskSimpleDuck12SetDuckTimerEt",
    "_ZNK35CTaskSimpleAffectSecondaryBehaviour5CloneEv",
    "_ZNK32CEntitySeekPosCalculatorXYOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector",
    "_ZNK41CEntitySeekPosCalculatorRadiusAngleOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector",
    "_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector",
    "_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector",
    "_ZNK32CEntitySeekPosCalculatorFixedPos20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 288; i < 296; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_37,
    "_ZN30CTaskComplexInvestigateDeadPed16ComputeTargetPosEP4CPedR7CVector",
    "_ZN8CPedList27BuildListFromGroup_NoLeaderEP19CPedGroupMembership",
    "_ZN8CPedList36BuildListFromGroup_NotInCar_NoLeaderEP19CPedGroupMembership",
    "_ZN8CPedList24BuildListOfPedsOfPedTypeEi",
    "_ZN8CPedList26RemovePedsAttackingPedTypeEi",
    "_ZN8CPedList19ExtractPedsWithGunsERS_",
    "_ZN10CFormation26GenerateGatherDestinationsEP8CPedListP4CPed",
    "_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 296; i < 304; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_38,
    "_ZN10CFormation22DistributeDestinationsEP8CPedList",
    "_ZN10CFormation34DistributeDestinations_CoverPointsEP8CPedList7CVector",
    "_ZN10CFormation35DistributeDestinations_PedsToAttackEP8CPedList",
    "_ZN10CFormation15FindCoverPointsE7CVectorf",
    "_ZN10CFormation24FindCoverPointsBehindBoxEP10CPointList7CVectorP7CMatrixPKS2_S6_S6_f",
    "_Z14TaskIsFightingi",
    "_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence",
    "_ZN20CTaskAllocatorAttack13TargetIsArmedEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 304; i < 312; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_39,
    "_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence",
    "_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence",
    "_ZN21CTaskAllocatorRetreat13AllocateTasksEP21CPedGroupIntelligence",
    "_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii",
    "_ZN33CTaskAllocatorPlayerCommandAttackC2EP4CPedii",
    "_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence",
    "_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence",
    "_ZN34CTaskAllocatorPlayerCommandRetreat13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 312; i < 320; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(tasks_wave11, tasks_w11_40,
    "_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence",
    "_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence",
    "_ZN30CTaskAllocatorKillThreatsBasic18ComputeClosestPedsER9CPedGroupS1_PP4CPed",
    "_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence",
    "_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence",
    "_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 320; i < 326; ++i)
        runEntry(c, kEntries[i], g);
}
