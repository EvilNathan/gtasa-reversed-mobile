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
// Triage round (r12: 625 bad of 1440; 64 symbols pass in no
// variant, no timeouts):
//  - StartAnim family (21 of the 64): y cases already reach
//    BlendAnimation and store the association in m_pAnim;
//    they fail on that one pointer lane (pool slot differs
//    between sides -- allocator state, not behaviour).
//  - Fix: z cases (runEntryCurated z=true) = curated +
//    zObjSide (vehicle model structure modelInfo+0x90 was
//    null, frame/col-data stand-ins, IK look-at rejection,
//    per-entry branch seeding: finished flags, null target
//    vehicle/entity, empty route, healed injured ped,
//    identity jetpack quaternion, clump-null fx gate) and,
//    in z mode only, expectNormShared normalises pool-slot
//    pointer lanes by pointee head and one-sided-near heap
//    lanes. Existing e/s/p/y cases keep the exact r12
//    comparison, so no pass can regress. z cases are added
//    per no-pass entry x iterations 1,2.
// Triage r13 (680 bad of 1568; 32 symbols pass in no
// variant, no timeouts; bad variants of verified symbols
// left alone): 10 StartAnim entries never got z cases
// (they failed y, not crashed, in r12) and 4 more failed
// z on the same m_pAnim lane -- heap association lanes
// carry an MTE tag / fixture-vs-heap identity that
// expectNormShared did not normalise (INFERENSI from the
// single-lane diffs). 18 entries crash in every variant.
// Fix: w cases (runEntryCurated w=true) for exactly the 32
// never-pass entries x iterations 1,2 = z seeding +
// wObjSide branch gates (finished/knocked-off/player-type/
// event-group-full/IK-latch/head-hit flag, CPedIK m_pPed
// stand-in, teleport world gates) and, in w mode only,
// untag + fixture/heap lane masking in expectNormShared.
// DestroyCarMelee CalculateSearch (243) is the atan2
// source fix from wave 9 triage. Existing cases untouched.
// BELUM TERBUKTI until next run.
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
// Triage round (r11: 537 bad of 1164; 138 symbols pass in no
// variant, 135 crash in all three e/s/p variants):
//  - Patterns (TERAMATI): StartAnim 37 + ProcessPed 31 +
//    SetPedPosition 14 + MakeAbortable 11 of the 138. Bodies
//    dereference BlendAnimation results, m_pUtility,
//    m_pTargetVehicle and m_pAnim without null checks, but
//    assoc groups were zeroed (null association array), the
//    clump was a zeroed buffer, and obj lanes were the entity
//    buffer read as association/utility. SitDown/StandUp
//    fails (orig=-1 rev=32767) are an adapter artefact: the
//    m_bIsFinished byte overlaps the m_pSubTask address byte,
//    which differs between per-side buffers.
//  - Adapter crash: expectNorm memcpy'd heap-lane pointees
//    with no mapped() guard (wave 9 fixed this in r9); the
//    guard is added here, and fakeGeneric zeroes x1/v0.
//  - Fix: shared-buffer curated y cases (reset -> original
//    -> snapshot -> reset -> reversed on Side o, like wave 9)
//    for the 138 no-pass entries, iterations 1 (in-vehicle,
//    abort prio 0) and 2 (on foot, abort prio 2): valid anim
//    association array/clump/wanted/group/route/utility
//    stand-ins, per-entry field overrides generated from the
//    class-header VALIDATE_OFFSETs, terminating fake task in
//    task-manager slots (FindInChain self-chain timeout root
//    cause, see wave 9), streaming/IK/ped-group reseeding,
//    ClumpOffset planted at 0x40. Existing e/s/p cases and
//    their per-side comparison are untouched.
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

void putVec(unsigned char* p, size_t off, float x, float y, float z) {
    put<float>(p, off, x);
    put<float>(p, off + 4, y);
    put<float>(p, off + 8, z);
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
    alignas(1024) unsigned char objBuf[0x1000]; // task fields in first 0xA8; tail guards static-as-ped reads
    alignas(1024) unsigned char eventBuf[0x400];
    alignas(1024) unsigned char subBuf[0xA8];
    alignas(1024) unsigned char intelBuf[0x400];
    alignas(1024) unsigned char auxBuf[0x1000];
    alignas(1024) unsigned char matBuf[0x80];
    alignas(1024) unsigned char clumpBuf[0x400];
    alignas(1024) unsigned char pedMat[0x80];
    alignas(1024) unsigned char fakeTask[0xA8];
    alignas(1024) unsigned char animBuf[0x6000];
    alignas(16) unsigned char assocGroups[256 * 0x20];
    Pool shared[12]{};
    unsigned char sharedFlags[12][64];
    struct RefNode { void* next; void* ref; };
    RefNode nodes[64];
    unsigned char workBuf[0x1000];
};

// Snapshot for shared-buffer curated y cases (Side o reused).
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
    unsigned char pedMat[0x80], fakeTask[0xA8], eventBuf[0x400];
    unsigned char sharedFlags[12][64];
    int sharedFree[12];
    Side::RefNode nodes[64];
};

struct Guards {
    Side o, r;
    bool zMode = false; // r12 z cases: wider lane normalisation
    bool wMode = false; // r13 w cases: untag + fixture/heap lanes
    Snap snap;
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
    // Curated y-case globals (r11 triage).
    static constexpr int kAnimBlocks = 10;
    unsigned char* animO = nullptr; unsigned char* animR = nullptr;
    int32_t* numAnimO = nullptr; int32_t* numAnimR = nullptr;
    unsigned char animSavedO[kAnimBlocks * 0x20];
    unsigned char animSavedR[kAnimBlocks * 0x20];
    int32_t numAnimSavedO = 0, numAnimSavedR = 0;
    int32_t* clumpOffO = nullptr; int32_t* clumpOffR = nullptr;
    int32_t clumpOffSavedO = 0, clumpOffSavedR = 0;
    unsigned char* streamingO = nullptr; unsigned char* streamingR = nullptr;
    unsigned char* activeO = nullptr; unsigned char* activeR = nullptr;
    unsigned char* ikO = nullptr; unsigned char* ikR = nullptr;
    unsigned char* seqO = nullptr; unsigned char* seqR = nullptr;
    unsigned char seqSavedO[64 * 0x70], seqSavedR[64 * 0x70];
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
        ok = resolve(c, "_ZN12CAnimManager14ms_aAnimBlocksE", animO, animR, false) && ok;
        ok = resolve(c, "_ZN12CAnimManager16ms_numAnimBlocksE", numAnimO, numAnimR, false) && ok;
        ok = resolve(c, "ClumpOffset", clumpOffO, clumpOffR, false) && ok;
        ok = resolve(c, "_ZN10CStreaming16ms_aInfoForModelE", streamingO, streamingR, false) && ok;
        ok = resolve(c, "_ZN10CPedGroups15ms_activeGroupsE", activeO, activeR, false) && ok;
        ok = resolve(c, "g_ikChainMan", ikO, ikR, false) && ok;
        ok = resolve(c, "_ZN14CTaskSequences15ms_taskSequenceE", seqO, seqR, false) && ok;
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
        if (animO) std::memcpy(animSavedO, animO, sizeof animSavedO);
        if (animR) std::memcpy(animSavedR, animR, sizeof animSavedR);
        if (numAnimO) numAnimSavedO = *numAnimO;
        if (numAnimR) numAnimSavedR = *numAnimR;
        if (clumpOffO) clumpOffSavedO = *clumpOffO;
        if (clumpOffR) clumpOffSavedR = *clumpOffR;
        if (seqO) std::memcpy(seqSavedO, seqO, sizeof seqSavedO);
        if (seqR) std::memcpy(seqSavedR, seqR, sizeof seqSavedR);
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

    // ---- r11 curated seeding (laneMode 6 wave9 / y cases wave10) ----
    // animBuf layout (not compared: assoc list head gains a heap
    // association whose address differs per side):
    //   +0x0000 static association array 512 x 0x20
    //   +0x4000 fake hierarchy, +0x4040 sequence array (1 null)
    //   +0x4080 clump, +0x4100 clump data, +0x4180 fake assoc
    //   +0x4200 assoc nodes, +0x4300 utility, +0x4340 go-to obj
    //   +0x4400 wait-for-door obj, +0x4500 route, +0x4600 route2
    //   +0x4700 ped group (0x4A0), +0x4C00 wanted (0x3A0)
    //   +0x5000 accident, +0x5100 entry/exit, +0x5200 interior
    //   +0x5600 weapon info, +0x5700 string, +0x5740 fake block
    void curatedSeed(Side& s, int iter, int entry) {
        unsigned char* ab = s.animBuf;
        std::memset(ab, 0, sizeof s.animBuf);
        unsigned char* hier = ab + 0x4000;
        unsigned char* seqs = ab + 0x4040;
        unsigned char* clump = ab + 0x4080;
        unsigned char* clumpData = ab + 0x4100;
        unsigned char* assoc = ab + 0x4180;
        unsigned char* nodes = ab + 0x4200;
        unsigned char* util = ab + 0x4300;
        unsigned char* goToObj = ab + 0x4340;
        unsigned char* waitObj = ab + 0x4400;
        unsigned char* route = ab + 0x4500;
        unsigned char* route2 = ab + 0x4600;
        unsigned char* group = ab + 0x4700;
        unsigned char* wanted = ab + 0x4C00;
        unsigned char* accident = ab + 0x5000;
        unsigned char* entryExit = ab + 0x5100;
        unsigned char* interior = ab + 0x5200;
        unsigned char* winfo = ab + 0x5600;
        unsigned char* str = ab + 0x5700;
        unsigned char* fakeBlock = ab + 0x5740;
        (void)entry;
        // Static associations: 1 node, flags 0 (no blend-out),
        // hierarchy fake (uncompressed, totalTime 1, block 0).
        for (int i = 0; i < 512; ++i) {
            unsigned char* a = ab + i * 0x20;
            put<int16_t>(a, 0x08, 1);                 // num nodes
            put<int16_t>(a, 0x0A, static_cast<int16_t>(i)); // animId
            put<int16_t>(a, 0x0C, 0);                 // animGrp
            put<uint16_t>(a, 0x0E, 0);                // flags
            put<void*>(a, 0x10, seqs);
            put<void*>(a, 0x18, hier);
        }
        put<void*>(hier, 0x08, seqs);
        put<float>(hier, 0x18, 1.0f);                 // totalTime
        // Clump + clump data (ClumpOffset planted at 0x40 by
        // reset) with one fake association (animId/grp -1, so
        // GetAssociation(id) misses and BlendAnimation inserts a
        // fresh heap association at the head, identically).
        put<void*>(clump, 0, g_genericVtable);
        put<void*>(clump, 0x08, s.auxBuf + 0x200);    // parent frame
        for (int list = 0; list < 3; ++list) {
            unsigned char* head = clump + 0x10 + list * 0x10;
            put<void*>(head, 0, head);
            put<void*>(head, 8, head);
        }
        put<void*>(clump, 0x40, clumpData);
        put<void*>(clumpData, 0x00, assoc + 8);       // sentinel next
        put<int16_t>(clumpData, 0x10, 1);             // num bones
        put<void*>(clumpData, 0x20, nodes);           // frame data
        put<void*>(assoc, 0, g_genericVtable);
        put<void*>(assoc, 0x10, clumpData);           // link prev
        put<int16_t>(assoc, 0x18, 1);                 // num nodes
        put<int16_t>(assoc, 0x1A, -1);                // animGrp
        put<void*>(assoc, 0x20, nodes);
        put<void*>(assoc, 0x28, hier);
        put<float>(assoc, 0x30, 1.0f);                // blendAmount
        put<float>(assoc, 0x38, 0.5f);                // currentTime
        put<float>(assoc, 0x3C, 1.0f);                // speed
        put<int16_t>(assoc, 0x44, -1);                // animId
        put<void*>(nodes, 0, s.auxBuf + 0x200);
        // Utility line-up + subtask-object stand-ins.
        put<float>(util, 0x0C, 3.0f);                 // groundZ
        put<int>(util, 0x10, 600);                    // blendTime
        put<int>(util, 0x18, 2);                      // targetDoor
        put<void*>(goToObj, 0, g_genericVtable);
        put<int>(goToObj, 0x10, 4);                   // moveState
        put<float>(goToObj, 0x14, 11.0f + iter);
        put<float>(goToObj, 0x18, 21.0f + iter);
        put<float>(goToObj, 0x1C, 3.0f);
        put<float>(goToObj, 0x20, 1.0f);              // radius
        put<void*>(waitObj, 0, g_genericVtable);
        put<void*>(waitObj, 0x10, s.entBuf);          // vehicle
        put<int>(waitObj, 0x18, 2);                   // door
        put<int>(waitObj, 0x1C, 2);                   // opposite door
        // Routes: route size 2, route2 empty.
        put<int>(route, 0, 2);
        for (int i = 0; i < 2; ++i) {
            float* pt = reinterpret_cast<float*>(route + 4 + i * 12);
            pt[0] = 7.0f + i; pt[1] = 8.0f; pt[2] = 9.0f;
        }
        // Ped group: ped is member + leader, created-by script.
        put<void*>(group + 0x10, 0x08, s.pedBuf);     // member 0
        put<void*>(group + 0x10, 0x40, s.pedBuf);     // leader (7)
        put<float>(group + 0x10, 0x48, 60.0f);        // maxSeparation
        put<int>(group, 0x498, 1);                    // createdBy
        // Wanted: level 1, room for pursuit cops, slots empty.
        put<int>(wanted, 0x00, 1);
        wanted[0x19] = 10;                            // maxCops
        wanted[0x1A] = 4;                             // maxCopCars
        put<int>(wanted, 0x2C, 1);                    // wanted level
        put<void*>(accident, 0, s.pedBuf);            // injured ped
        // Entry/exit: small rect, spawn at entity position.
        put<float>(entryExit, 0x08, 9.0f);            // rect left
        put<float>(entryExit, 0x0C, 11.0f);           // rect right
        put<float>(entryExit, 0x10, 19.0f);           // rect top
        put<float>(entryExit, 0x14, 21.0f);           // rect bottom
        put<float>(entryExit, 0x18, 3.0f);            // pz
        put<float>(entryExit, 0x20, 10.0f + iter);    // spawnx
        put<float>(entryExit, 0x24, 20.0f + iter);    // spawny
        put<float>(entryExit, 0x28, 3.0f);            // spawnz
        put<float>(entryExit, 0x2C, 90.0f);           // spawnrot
        put<int16_t>(winfo, 0x20, 5);                 // burst shots
        std::snprintf(reinterpret_cast<char*>(str), 16, "w9grp0");
        std::snprintf(reinterpret_cast<char*>(fakeBlock), 16, "w9grp0");
        fakeBlock[0x10] = 1;                          // loaded
        put<int>(fakeBlock, 0x18, 64);                // numAnims
        // Assoc groups over the static array; block pointer is
        // replanted per side in curatedObjSide (lib anim blocks,
        // so blockIndex pointer arithmetic stays in range).
        for (int i = 0; i < 256; ++i) {
            unsigned char* grp = s.assocGroups + i * 0x20;
            put<void*>(grp, 0x00, fakeBlock);
            put<void*>(grp, 0x08, ab);
            put<int>(grp, 0x10, 512);
            put<int>(grp, 0x18, i);
        }
        // Separate ped matrix (r11 DestroyCarMelee angle fail:
        // ped and entity shared one matrix, so the reversed
        // angle read identical positions and produced 0).
        std::memset(s.pedMat, 0, sizeof s.pedMat);
        put<float>(s.pedMat, 0x00, 1.0f);
        put<float>(s.pedMat, 0x14, 1.0f);
        put<float>(s.pedMat, 0x28, 1.0f);
        put<float>(s.pedMat, 0x30, 11.0f + iter);
        put<float>(s.pedMat, 0x34, 21.0f + iter);
        put<float>(s.pedMat, 0x38, 3.0f);
        put<void*>(s.pedBuf, 0x18, s.pedMat);
        // Terminating fake task for task-manager slots (r11
        // timeout root cause: slots were the recording subtask
        // whose GetSubTask returned itself, so FindInChain for
        // an unmatched type never ended).
        std::memset(s.fakeTask, 0, sizeof s.fakeTask);
        put<void*>(s.fakeTask, 0, g_fakeVtable);
        put<void*>(s.fakeTask, 0x08, s.objBuf);       // parent
        put<int>(s.fakeTask, 0x18, 200);              // task type
        put<int>(s.fakeTask, 0x1C, 1);                // simple
        put<void*>(s.fakeTask, 0x20, s.fakeTask);     // clone return
        put<int>(s.fakeTask, 0x28, 1);                // abortable
        for (int off = 0x08; off < 0x60; off += 8)
            put<void*>(s.intelBuf, off, s.fakeTask);
        put<void*>(s.intelBuf, 0x60, s.pedBuf);
        put<void*>(s.intelBuf, 0xC8, s.pedBuf);
        put<int>(s.intelBuf, 0x414, 0);               // stuck counter
        // Recording subtask: curated fields, chain terminates.
        std::memset(s.subBuf + 0x18, 0, 0xA8 - 0x18);
        put<void*>(s.subBuf, 0x10, s.fakeTask);
        put<int>(s.subBuf, 0x18, 203);
        put<int>(s.subBuf, 0x1C, 1);
        put<void*>(s.subBuf, 0x20, s.subBuf);
        put<int>(s.subBuf, 0x28, 1);
        // Self object: zeroed scalars, entity pointer lanes;
        // per-entry field overrides run in curatedObjSide after
        // parent/subtask planting.
        std::memset(s.objBuf + 0x10, 0, 0xA8 - 0x10);
        for (int off = 0x18; off < 0xA8; off += 8)
            put<void*>(s.objBuf, off, s.entBuf);
        // Ped/entity curated fixes over super-seeding.
        for (unsigned char* buf : {s.entBuf, s.pedBuf}) {
            put<void*>(buf, 0x20, clump);             // RwObject
            put<void*>(buf, 0x150, nullptr);          // attach ent
            put<void*>(buf, 0x5F8, nullptr);          // fire
            put<void*>(buf, 0x650, clump);            // weapon clump
            put<int>(buf, 0x630, 0);                  // anim group
            put<int>(buf, 0x720, 4);                  // ped type
            put<int>(buf, 0x730, 0);                  // weapon slot 0
            put<int>(buf, 0x8DC, 0);                  // current weapon
            put<void*>(buf, 0x900, nullptr);          // fire
        }
        s.entBuf[0x5A] = 2;                           // vehicle
        put<float>(s.entBuf, 0x634, 1000.0f);         // veh health
        put<int>(s.entBuf, 0x734, 0);                 // vehicle type
        put<int>(s.entBuf, 0x738, 0);                 // subtype
        s.entBuf[0x6AB] = 0;                          // hassle byte
        put<void*>(s.entBuf, 0x5A0, s.pedBuf);        // driver
        put<void*>(s.entBuf, 0x5A8, s.pedBuf);        // passenger 0
        // Handling stand-in: zeroed (anim-group byte +0xDE = 0).
        std::memset(s.auxBuf + 0x200, 0, 0x200);
        // Col bound: min(-1,-1,0) max(1,1,2), sphere radius 2.
        unsigned char* col = s.auxBuf + 0x800;
        std::memset(col, 0, 0x100);
        put<float>(col, 0x00, -1.0f);
        put<float>(col, 0x04, -1.0f);
        put<float>(col, 0x0C, 1.0f);
        put<float>(col, 0x10, 1.0f);
        put<float>(col, 0x14, 2.0f);
        put<float>(col, 0x24, 2.0f);
        put<void*>(s.auxBuf + 0x400, 0x30, col);      // col model
        put<void*>(s.auxBuf + 0x400, 0x40, clump);    // RwObject
        // Player data: wanted + group id.
        put<void*>(s.auxBuf, 0x00, wanted);
        put<int>(s.auxBuf, 0x4C, 0);
        (void)interior;
    }

    // Cross-seeding ported from wave 9 superSeed (curated only):
    // ent/ped survive being read as ped/vehicle/physical.
    void superSeed(Side& s, int iter) {
        unsigned char* aux = s.auxBuf;
        put<void*>(aux, 0x08, aux + 0x200);
        put<void*>(aux, 0x10, s.pedBuf);
        put<void*>(aux, 0x40, s.entBuf);
        put<void*>(aux + 0x400, 0, g_genericVtable);
        std::snprintf(reinterpret_cast<char*>(aux + 0x40C), 16,
                      "w9model");
        put<void*>(aux + 0x400, 0x28, aux + 0x200);
        put<void*>(aux + 0x400, 0x30, aux + 0x800);
        put<float>(aux + 0x400, 0x38, 100.0f);
        for (int i = 0; i < 0x20; i += 4)
            put<float>(aux + 0x600, i, 1.0f);
        for (unsigned char* buf : {s.entBuf, s.pedBuf}) {
            put<void*>(buf, 0xE0, &s.nodes[0]);
            for (int i = 0; i < 6; ++i)
                put<void*>(buf, 0xF0 + i * 8, s.entBuf);
            put<void*>(buf, 0x128, s.entBuf);
            put<void*>(buf, 0x180, s.entBuf);
            put<void*>(buf, 0x190, aux + 0x200);
            put<void*>(buf, 0x198, g_genericVtable);
            put<void*>(buf, 0x340, g_genericVtable);
            put<void*>(buf, 0x4A8, aux + 0x200);  // pHandling
            put<void*>(buf, 0x4B0, aux + 0x200);
            put<void*>(buf, 0x538, s.intelBuf);
            put<void*>(buf, 0x540, aux);
            put<void*>(buf, 0x550, s.entBuf);
            put<void*>(buf, 0x558, s.entBuf);
            if (iter == 1 || iter == 3) buf[0x585] = 1;
            for (int i = 0; i < 19; ++i)
                put<void*>(buf, 0x598 + i * 8, aux + 0x200);
            put<void*>(buf, 0x5A0, s.pedBuf);
            put<void*>(buf, 0x5A8, s.pedBuf);
            put<void*>(buf, 0x5F0, s.entBuf);
            put<void*>(buf, 0x638, s.entBuf);
            put<void*>(buf, 0x640, s.entBuf);
            put<void*>(buf, 0x658, aux + 0x200);
            put<void*>(buf, 0x660, aux + 0x200);
            put<void*>(buf, 0x668, aux + 0x200);
            put<void*>(buf, 0x698, s.entBuf);
            put<float>(buf, 0x6AC, 100.0f);
            put<float>(buf, 0x6B0, 100.0f);
            put<float>(buf, 0x6C4, 0.5f);
            put<float>(buf, 0x6C8, 0.5f);
            put<void*>(buf, 0x6D8, s.entBuf);
            put<void*>(buf, 0x6F8, s.entBuf);
            put<void*>(buf, 0x708, s.entBuf);
            put<void*>(buf, 0x710, s.entBuf);
            put<void*>(buf, 0x718, aux + 0x200);
            put<void*>(buf, 0x728, aux + 0x600);
            put<void*>(buf, 0x8E0, s.entBuf);
            put<void*>(buf, 0x8E8, s.entBuf);
            put<void*>(buf, 0x910, s.entBuf);
            put<void*>(buf, 0x940, s.entBuf);
            put<void*>(buf, 0x968, aux + 0x200);
            put<void*>(buf, 0x970, aux + 0x200);
        }
    }
    static void seedAnim(unsigned char* blocks, int32_t* num) {
        static const char* const kNames[kAnimBlocks] = {
            "w9grp0", "w9grp1", "w9grp2", "w9grp3", "beach",
            "sunbathe", "playidles", "gangs", "attractors", "ghands"};
        std::memset(blocks, 0, kAnimBlocks * 0x20);
        for (int i = 0; i < kAnimBlocks; ++i) {
            std::snprintf(reinterpret_cast<char*>(blocks + i * 0x20), 16,
                          "%s", kNames[i]);
            blocks[i * 0x20 + 0x10] = 1;              // loaded
            put<int16_t>(blocks + i * 0x20, 0x12, 3); // numRefs
            put<int32_t>(blocks + i * 0x20, 0x14, i * 4);
            put<int32_t>(blocks + i * 0x20, 0x18, 64); // numAnims
        }
        *num = kAnimBlocks;
    }
    // Shared-buffer curated reset on Side o (either library).
    void resetCurated(int iter, int entry) {
        Side& s = o;
        seedSide(s, iter);
        superSeed(s, iter);
        curatedSeed(s, iter, entry);
        // Event: generic vtable, zeroed fields (type/prio 0).
        std::memset(s.eventBuf, 0, sizeof s.eventBuf);
        put<void*>(s.eventBuf, 0, g_genericVtable);
        if (refSlotO) *refSlotO = &s.nodes[0];
        if (refSlotR) *refSlotR = &s.nodes[0];
        for (unsigned char* pl : {playersO, playersR}) {
            if (!pl) continue;
            std::memset(pl, 0, 0x400);
            put<void*>(pl, 0, s.pedBuf);
            put<void*>(pl, 0x08, s.animBuf + 0x4C00); // wanted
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
        if (modelO)
            for (int i = 0; i < kModelInfos; ++i)
                modelO[i] = s.auxBuf + 0x400;
        if (modelR)
            for (int i = 0; i < kModelInfos; ++i)
                modelR[i] = s.auxBuf + 0x400;
        if (clumpOffO) *clumpOffO = 0x40;
        if (clumpOffR) *clumpOffR = 0x40;
        for (unsigned char* st : {streamingO, streamingR}) {
            if (!st) continue;
            for (int i = 0; i < 1025; ++i) {
                unsigned char* e = st + i * 0x14;
                put<int16_t>(e, 0, -1);
                put<int16_t>(e, 2, -1);
                e[0x10] = 1;
            }
            for (int i = 25575; i < 25601; ++i) {
                unsigned char* e = st + i * 0x14;
                put<int16_t>(e, 0, -1);
                put<int16_t>(e, 2, -1);
                e[0x10] = 1;
            }
        }
        for (unsigned char* a : {activeO, activeR})
            if (a) std::memset(a, 0, 8);
        for (unsigned char* ik : {ikO, ikR})
            if (ik) std::memset(ik, 0, 0xF30);
        for (unsigned char* seq : {seqO, seqR})
            if (seq) std::memset(seq, 0, 64 * 0x70);
        std::srand(4242 + iter);
    }
    void snapshot() {
        Side& s = o;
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
        std::memcpy(snap.pedMat, s.pedMat, sizeof snap.pedMat);
        std::memcpy(snap.fakeTask, s.fakeTask, sizeof snap.fakeTask);
        std::memcpy(snap.eventBuf, s.eventBuf, sizeof snap.eventBuf);
        std::memcpy(snap.sharedFlags, s.sharedFlags, sizeof snap.sharedFlags);
        for (int i = 0; i < 12; ++i) snap.sharedFree[i] = s.shared[i].freeIndex;
        std::memcpy(snap.nodes, s.nodes, sizeof snap.nodes);
    }

    // Per-entry curated field overrides, generated from the
    // class-header VALIDATE_OFFSETs of the 138 r11 no-pass
    // classes (field-name classification; see header note).
    // Runs after parent/subtask planting, so a field at +0x10
    // (m_pAnim / m_pTargetVehicle / m_pHoldEntity ...) wins
    // over m_pSubTask for simple tasks that never read it.
    void curatedObjSide(bool origSide, int iter, int entry) {
        Side& s = o;
        unsigned char* obj = s.objBuf;
        unsigned char* ab = s.animBuf;
        unsigned char* ent = s.entBuf;
        unsigned char* ped = s.pedBuf;
        unsigned char* assoc = ab + 0x4180;
        unsigned char* hier = ab + 0x4000;
        unsigned char* clump = ab + 0x4080;
        unsigned char* util = ab + 0x4300;
        unsigned char* goToObj = ab + 0x4340;
        unsigned char* waitObj = ab + 0x4400;
        unsigned char* route = ab + 0x4500;
        unsigned char* route2 = ab + 0x4600;
        unsigned char* group = ab + 0x4700;
        unsigned char* wanted = ab + 0x4C00;
        unsigned char* accident = ab + 0x5000;
        unsigned char* entryExit = ab + 0x5100;
        unsigned char* interior = ab + 0x5200;
        unsigned char* winfo = ab + 0x5600;
        unsigned char* str = ab + 0x5700;
        unsigned char* blocks = origSide ? animO : animR;
        unsigned char* block4 = blocks ? blocks + 4 * 0x20 : ab + 0x5740;
        unsigned char* block5 = blocks ? blocks + 5 * 0x20 : ab + 0x5740;
        if (blocks)
            for (int i = 0; i < 256; ++i)
                put<void*>(s.assocGroups + i * 0x20, 0x00,
                           blocks + (i % kAnimBlocks) * 0x20);
        (void)route2; (void)str;
        switch (entry) {
case 4: // CTaskSimpleAchieveHeading
    put<float>(obj, 0x10, 0.5f); // m_fDesiredHeading
    put<float>(obj, 0x14, 1.0f); // m_fHeadingChangeRateFrac
    put<float>(obj, 0x18, 0.1f); // m_fHeadingTolerance
    break;
case 6: // CTaskSimpleArrestPed
    put<void*>(obj, 0x10, ent); // m_pArrestedPed
    obj[0x18] = 0; // m_bIsFinished
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 14: // CTaskSimpleCarDrive
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    put<void*>(obj, 0x20, util); // m_pUtility
    std::memset(obj + 0x28, 0, 12); // m_passengerTimer
    std::memset(obj + 0x64, 0, 12); // m_broadcastStolenCarTimer
    break;
case 17: // CTaskSimpleCarForcePedOut
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    put<int>(obj, 0x18, 2); // m_iTargetDoor
    break;
case 20: // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse
    put<void*>(obj, 0x10, goToObj); // m_pTaskGoToPoint
    put<void*>(obj, 0x18, waitObj); // m_pTaskWaitForDoor
    break;
case 24: // CTaskSimpleCarSetPedInAsDriver
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<void*>(obj, 0x28, util); // m_pUtility
    obj[0x30] = 0; // m_bWarpingInToCar
    obj[0x31] = 0; // m_nDoorFlagsToClear
    obj[0x32] = 0; // m_nNumGettingInToClear
    break;
case 25: // CTaskSimpleCarSetPedInAsPassenger
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    obj[0x38] = 0; // m_bWarpingInToCar
    obj[0x39] = 0; // m_nDoorFlagsToClear
    obj[0x3A] = 0; // m_nNumGettingInToClear
    break;
case 26: // CTaskSimpleCarSetPedOut
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    put<int>(obj, 0x18, 2); // m_iTargetDoor
    obj[0x20] = 0; // m_nDoorFlagsToClear
    obj[0x21] = 0; // m_nNumGettingInToClear
    break;
case 27: // CTaskSimpleCarSetPedSlowDraggedOut
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    put<int>(obj, 0x18, 2); // m_iTargetDoor
    break;
case 28: // CTaskSimpleCarSetTempAction
    put<int>(obj, 0x78, 1000); // m_iTime
    break;
case 41: // CTaskSimpleDoHandSignal
    obj[0x10] = 0; // m_initialised
    break;
case 49: // CTaskSimpleFacial
    std::memset(obj + 0x10, 0, 12); // m_timer
    put<int>(obj, 0x1C, 0); // m_type
    put<int>(obj, 0x20, 1000); // m_duration
    break;
case 51: // CTaskSimpleFight
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bIsInControl
    obj[0x12] = 0; // m_bAnimsReferenced
    put<int>(obj, 0x14, 0); // m_nRequiredAnimGroup
    put<int>(obj, 0x18, 0); // m_nIdlePeriod
    put<int16_t>(obj, 0x1A, 0); // m_nIdleCounter
    put<int>(obj, 0x1C, 0); // m_nContinueStrike
    obj[0x1D] = 0; // m_nChainCounter
    put<void*>(obj, 0x20, ent); // m_pTargetEntity
    put<void*>(obj, 0x28, assoc); // m_pAnim
    put<void*>(obj, 0x30, assoc); // m_pIdleAnim
    put<int>(obj, 0x38, 0); // m_nComboSet
    obj[0x39] = 0; // m_nCurrentMove
    put<int16_t>(obj, 0x3A, 0); // m_nNextCommand
    obj[0x3B] = 0; // m_nLastCommand
    break;
case 54: // CTaskSimpleGetUp
    obj[0x11] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 56: // CTaskSimpleGoToPoint
    break;
case 57: // CTaskSimpleGoToPointFine
    break;
case 60: // CTaskSimpleHoldEntity
    put<void*>(obj, 0x10, ent); // m_pHoldEntity
    putVec(obj, 0x18, 12.0f, 22.0f, 3.0f); // m_vecAttachOffset
    put<int>(obj, 0x24, 0); // m_nBoneId
    obj[0x25] = 0; // m_nOrientateFlags
    put<float>(obj, 0x28, 0.0f); // m_fHeadingOffset
    put<int>(obj, 0x2C, 0); // m_nAnimId
    put<int>(obj, 0x30, 0); // m_nAnimGroup
    put<int>(obj, 0x34, 0); // m_nAnimFlags
    put<void*>(obj, 0x38, nullptr); // m_pAnimBlock
    put<void*>(obj, 0x40, hier); // m_pAnimHierarchy
    obj[0x48] = 0; // m_bIsFinished
    obj[0x49] = 0; // m_bIsFirstTime
    put<void*>(obj, 0x50, assoc); // m_pAnim
    break;
case 61: // CTaskSimpleHurtPedWithCar
    put<void*>(obj, 0x10, ent); // m_pVehicle
    put<float>(obj, 0x18, 1.0f); // m_fImpulseMagnitude
    obj[0x1C] = 0; // m_bWillKillPed
    break;
case 65: // CTaskSimpleJetPack
    obj[0x10] = 0; // m_bIsFinished
    obj[0x14] = 0; // m_bSwitchedWeapons
    obj[0x15] = 0; // m_nThrustStop
    put<int16_t>(obj, 0x16, 0); // m_nThrustFwd
    put<float>(obj, 0x18, 0.0f); // m_fThrustStrafe
    put<float>(obj, 0x1C, 0.0f); // m_fThrustAngle
    putVec(obj, 0x38, 12.0f, 22.0f, 3.0f); // m_vecOldSpeed
    put<void*>(obj, 0x48, clump); // m_pJetPackClump
    put<void*>(obj, 0x50, assoc); // m_pAnim
    putVec(obj, 0x58, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<float>(obj, 0x64, 10.0f); // m_fCruiseHeight
    put<int>(obj, 0x68, 0); // m_nHoverTime
    put<int>(obj, 0x6C, 0); // m_nStartHover
    put<void*>(obj, 0x78, nullptr); // m_pFxSysL
    put<void*>(obj, 0x80, nullptr); // m_pFxSysR
    break;
case 67: // CTaskSimpleKillPedWithCar
    put<void*>(obj, 0x10, ent); // m_pVehicle
    put<float>(obj, 0x18, 1.0f); // m_fImpulseMagnitude
    break;
case 73: // CTaskSimplePlayerOnFoot
    putVec(obj, 0x10, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x1C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x20, 0); // m_nEdgeSurfaceType
    put<void*>(obj, 0x28, nullptr); // m_pClimbEnt
    break;
case 75: // CTaskSimpleRunAnimLoopedMiddle
    put<int>(obj, 0x1C, 0); // m_animGroup
    put<int>(obj, 0x20, 0); // m_animID
    put<int>(obj, 0x24, 0); // m_flags
    put<void*>(obj, 0x28, str); // m_animName
    put<void*>(obj, 0x40, str); // m_animGroupName
    put<void*>(obj, 0x50, hier); // m_pAnimHierarchy
    put<float>(obj, 0x58, 4.0f); // m_fBlendDelta
    put<float>(obj, 0x64, 0.0f); // m_loopStartTime
    put<float>(obj, 0x68, 0.5f); // m_loopEndTime
    std::memset(obj + 0x70, 0, 12); // m_timer
    put<int>(obj, 0x7C, 307); // m_iTaskType
    break;
case 80: // CTaskSimpleSetPedAsAutoDriver
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    break;
case 82: // CTaskSimpleSitDown
    put<int>(obj, 0x10, 0); // m_sitOnStep
    obj[0x11] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 83: // CTaskSimpleSitIdle
    put<int>(obj, 0x10, 0); // m_sitOnStep
    obj[0x11] = 0; // m_bIsFinished
    put<int>(obj, 0x14, 1000); // m_iDuration
    put<void*>(obj, 0x18, assoc); // m_pAnim
    std::memset(obj + 0x20, 0, 12); // m_timer
    break;
case 86: // CTaskSimpleStandUp
    put<int>(obj, 0x10, 0); // m_sitOnStep
    obj[0x11] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 88: // CTaskSimpleSwim
    obj[0x10] = 0; // m_bAddedIdleAnim
    obj[0x11] = 0; // m_bAnimsReferenced
    put<int16_t>(obj, 0x12, 0); // m_nSwimState
    put<int>(obj, 0x14, 191); // m_nSwimAnim
    put<float>(obj, 0x18, 1.0f); // m_fControlSpeed
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<void*>(obj, 0x28, ent); // m_pTargetPed
    put<float>(obj, 0x30, 0.0f); // m_fDiveAngle
    put<float>(obj, 0x34, 0.0f); // m_fRollAngle
    put<float>(obj, 0x38, 0.0f); // m_fPitchTorso
    put<float>(obj, 0x3C, 0.0f); // m_fRollTorso
    put<float>(obj, 0x40, 0.0f); // m_fDiveSurfaceSpeed
    put<int>(obj, 0x44, 0); // m_nLastParticleTime
    put<void*>(obj, 0x48, nullptr); // m_pClimbEnt
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x5C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x60, 0); // m_nEdgeSurfaceType
    put<float>(obj, 0x64, 0.0f); // fDistanceOffset
    put<float>(obj, 0x68, 0.0f); // m_fStopTimer
    put<int>(obj, 0x6C, 0); // m_nSwimTimer
    put<void*>(obj, 0x70, nullptr); // m_pFxSys
    obj[0x78] = 0; // m_playedDiveSplash
    break;
case 89: // CTaskSimpleThrowControl
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, ent); // m_pTargetEntity
    putVec(obj, 0x20, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    break;
case 92: // CTaskSimpleTriggerEvent
    break;
case 93: // CTaskSimpleTriggerLookAt
    put<void*>(obj, 0x10, ent); // m_pEntity
    put<int>(obj, 0x18, 1000); // m_time
    putVec(obj, 0x20, 12.0f, 22.0f, 3.0f); // m_offsetPos
    break;
case 97: // CTaskSimpleWaitUntilPedIsInCar
    put<void*>(obj, 0x10, ent); // m_pTargetPed
    break;
case 109: // CTaskComplexEvasiveDiveAndGetUp
    put<void*>(obj, 0x18, ent); // m_pTargetVehicle
    break;
case 110: // CTaskComplexFallToDeath
    break;
case 149: // CTaskSimpleFacial
    std::memset(obj + 0x10, 0, 12); // m_timer
    put<int>(obj, 0x1C, 0); // m_type
    put<int>(obj, 0x20, 1000); // m_duration
    break;
case 150: // CTaskSimpleFall
    obj[0x10] = 0; // m_bIsFinished
    put<int>(obj, 0x14, 0); // m_animID
    put<int>(obj, 0x18, 0); // m_animGroup
    put<void*>(obj, 0x20, assoc); // m_pAnim
    put<int>(obj, 0x2C, 0); // m_nPauseCountdown
    break;
case 153: // CTaskSimpleGangDriveBy
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bAnimsReferenced
    obj[0x12] = 0; // m_bSeatRHS
    obj[0x13] = 0; // m_bInRangeToShoot
    obj[0x14] = 0; // m_bInWeaponRange
    obj[0x15] = 0; // m_bReachedAbortRange
    obj[0x16] = 0; // m_bFromScriptCommand
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    obj[0x19] = 0; // m_nBurstShots
    put<int16_t>(obj, 0x1A, 0); // m_nDrivebyStyle
    obj[0x1B] = 0; // m_nFrequencyPercentage
    put<int>(obj, 0x1C, 0); // m_nFakeShootDirn
    put<int16_t>(obj, 0x1E, 0); // m_nAttackTimer
    put<int>(obj, 0x20, 0); // m_nLOSCheckTime
    obj[0x24] = 0; // m_bLOSBlocked
    put<float>(obj, 0x28, 10.0f); // m_fAbortRange
    put<int>(obj, 0x2C, 0); // m_nRequiredAnim
    put<int>(obj, 0x30, 0); // m_nRequiredAnimGroup
    put<void*>(obj, 0x38, assoc); // m_pAnim
    put<void*>(obj, 0x40, winfo); // m_pWeaponInfo
    put<void*>(obj, 0x48, ent); // m_pTargetEntity
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecCoords
    break;
case 155: // CTaskSimpleGoToPoint
    break;
case 156: // CTaskSimpleGoToPointFine
    break;
case 158: // CTaskSimpleHoldEntity
    put<void*>(obj, 0x10, ent); // m_pHoldEntity
    putVec(obj, 0x18, 12.0f, 22.0f, 3.0f); // m_vecAttachOffset
    put<int>(obj, 0x24, 0); // m_nBoneId
    obj[0x25] = 0; // m_nOrientateFlags
    put<float>(obj, 0x28, 0.0f); // m_fHeadingOffset
    put<int>(obj, 0x2C, 0); // m_nAnimId
    put<int>(obj, 0x30, 0); // m_nAnimGroup
    put<int>(obj, 0x34, 0); // m_nAnimFlags
    put<void*>(obj, 0x38, nullptr); // m_pAnimBlock
    put<void*>(obj, 0x40, hier); // m_pAnimHierarchy
    obj[0x48] = 0; // m_bIsFinished
    obj[0x49] = 0; // m_bIsFirstTime
    put<void*>(obj, 0x50, assoc); // m_pAnim
    break;
case 162: // CTaskSimplePlayerOnFoot
    putVec(obj, 0x10, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x1C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x20, 0); // m_nEdgeSurfaceType
    put<void*>(obj, 0x28, nullptr); // m_pClimbEnt
    break;
case 164: // CTaskSimpleSwim
    obj[0x10] = 0; // m_bAddedIdleAnim
    obj[0x11] = 0; // m_bAnimsReferenced
    put<int16_t>(obj, 0x12, 0); // m_nSwimState
    put<int>(obj, 0x14, 191); // m_nSwimAnim
    put<float>(obj, 0x18, 1.0f); // m_fControlSpeed
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<void*>(obj, 0x28, ent); // m_pTargetPed
    put<float>(obj, 0x30, 0.0f); // m_fDiveAngle
    put<float>(obj, 0x34, 0.0f); // m_fRollAngle
    put<float>(obj, 0x38, 0.0f); // m_fPitchTorso
    put<float>(obj, 0x3C, 0.0f); // m_fRollTorso
    put<float>(obj, 0x40, 0.0f); // m_fDiveSurfaceSpeed
    put<int>(obj, 0x44, 0); // m_nLastParticleTime
    put<void*>(obj, 0x48, nullptr); // m_pClimbEnt
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x5C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x60, 0); // m_nEdgeSurfaceType
    put<float>(obj, 0x64, 0.0f); // fDistanceOffset
    put<float>(obj, 0x68, 0.0f); // m_fStopTimer
    put<int>(obj, 0x6C, 0); // m_nSwimTimer
    put<void*>(obj, 0x70, nullptr); // m_pFxSys
    obj[0x78] = 0; // m_playedDiveSplash
    break;
case 167: // CTaskSimpleUseGun
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bIsInControl
    obj[0x12] = 0; // m_bMoveControl
    obj[0x13] = 0; // m_bFiredGun
    obj[0x14] = 0; // m_bBlockedLOS
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecMoveCommand
    put<void*>(obj, 0x28, ent); // m_pTargetEntity
    putVec(obj, 0x30, 12.0f, 22.0f, 3.0f); // m_vecCoords
    put<void*>(obj, 0x40, assoc); // m_pAnim
    put<void*>(obj, 0x48, winfo); // m_pWeaponInfo
    put<int>(obj, 0x50, 0); // m_nBurstLength
    put<int16_t>(obj, 0x52, 0); // m_nBurstShots
    put<int>(obj, 0x54, 0); // m_nCountDownFrames
    obj[0x55] = 0; // m_armIkInUse
    obj[0x56] = 0; // m_lookIkInUse
    obj[0x57] = 0; // m_bAimImmediate
    break;
case 168: // CTaskSimpleArrestPed
    put<void*>(obj, 0x10, ent); // m_pArrestedPed
    obj[0x18] = 0; // m_bIsFinished
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 169: // CTaskSimpleBeHit
    put<void*>(obj, 0x10, ent); // m_pAttacker
    obj[0x18] = 0; // m_bIsFinished
    obj[0x19] = 0; // m_bAnimAdded
    put<int>(obj, 0x1C, 0); // m_nAnimId
    put<int>(obj, 0x20, 0); // m_nAnimGroup
    put<int>(obj, 0x24, 0); // m_eHitZone
    put<int>(obj, 0x28, 0); // m_nHitPower
    put<int>(obj, 0x2C, 0); // m_nDirn
    put<void*>(obj, 0x30, assoc); // m_pAnim
    break;
case 170: // CTaskSimpleBeHitWhileMoving
    obj[0x10] = 0; // m_bIsFinished
    put<int>(obj, 0x14, 0); // m_nHitLevel
    put<int>(obj, 0x18, 0); // m_nDirn
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 172: // CTaskSimpleCarAlign
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    putVec(obj, 0x28, 12.0f, 22.0f, 3.0f); // m_vTargetDoorPos
    put<int>(obj, 0x34, 2); // m_iTargetDoor
    put<void*>(obj, 0x38, util); // m_pUtility
    break;
case 173: // CTaskSimpleCarCloseDoorFromInside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 174: // CTaskSimpleCarCloseDoorFromOutside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 175: // CTaskSimpleCarFallOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 176: // CTaskSimpleCarGetIn
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x30, ent); // m_pTargetVehicle
    put<int>(obj, 0x38, 2); // m_iTargetDoor
    put<void*>(obj, 0x40, util); // m_pUtility
    break;
case 177: // CTaskSimpleCarGetOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    obj[0x20] = 0; // m_bIsUpsideDown
    put<void*>(obj, 0x28, ent); // m_pTargetVehicle
    put<int>(obj, 0x30, 2); // m_iTargetDoor
    put<void*>(obj, 0x38, util); // m_pUtility
    break;
case 178: // CTaskSimpleCarJumpOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x2C, 2); // m_iTargetDoor
    obj[0x30] = 0; // m_nDoorFlagsToClear
    obj[0x31] = 0; // m_nNumGettingInToClear
    put<void*>(obj, 0x38, util); // m_pUtility
    break;
case 179: // CTaskSimpleCarOpenDoorFromOutside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 180: // CTaskSimpleCarOpenLockedDoorFromOutside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 181: // CTaskSimpleCarShuffle
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 182: // CTaskSimpleCarSlowBeDraggedOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 183: // CTaskSimpleCarSlowDragPedOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 185: // CTaskSimpleDie
    put<int>(obj, 0x10, 0); // m_animGroup
    put<int>(obj, 0x14, 0); // m_animID
    put<void*>(obj, 0x18, hier); // m_pAnimHierarchy
    put<int>(obj, 0x20, 0); // m_flags
    put<float>(obj, 0x24, 4.0f); // m_fBlendDelta
    put<float>(obj, 0x28, 1.0f); // m_fAnimSpeed
    put<void*>(obj, 0x30, assoc); // m_pAnim
    break;
case 186: // CTaskSimpleEvasiveDive
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    obj[0x18] = 0; // m_bIsFinished
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 187: // CTaskSimpleEvasiveStep
    put<void*>(obj, 0x10, ent); // m_pTargetEntity
    obj[0x18] = 0; // m_bIsFinished
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 188: // CTaskSimpleFall
    obj[0x10] = 0; // m_bIsFinished
    put<int>(obj, 0x14, 0); // m_animID
    put<int>(obj, 0x18, 0); // m_animGroup
    put<void*>(obj, 0x20, assoc); // m_pAnim
    put<int>(obj, 0x2C, 0); // m_nPauseCountdown
    break;
case 189: // CTaskSimpleGetUp
    obj[0x11] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 190: // CTaskSimpleGiveCPR
    put<void*>(obj, 0x18, accident); // m_pAccident
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 191: // CTaskSimpleHitHead
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 192: // CTaskSimpleHoldEntity
    put<void*>(obj, 0x10, ent); // m_pHoldEntity
    putVec(obj, 0x18, 12.0f, 22.0f, 3.0f); // m_vecAttachOffset
    put<int>(obj, 0x24, 0); // m_nBoneId
    obj[0x25] = 0; // m_nOrientateFlags
    put<float>(obj, 0x28, 0.0f); // m_fHeadingOffset
    put<int>(obj, 0x2C, 0); // m_nAnimId
    put<int>(obj, 0x30, 0); // m_nAnimGroup
    put<int>(obj, 0x34, 0); // m_nAnimFlags
    put<void*>(obj, 0x38, nullptr); // m_pAnimBlock
    put<void*>(obj, 0x40, hier); // m_pAnimHierarchy
    obj[0x48] = 0; // m_bIsFinished
    obj[0x49] = 0; // m_bIsFirstTime
    put<void*>(obj, 0x50, assoc); // m_pAnim
    break;
case 193: // CTaskSimplePickUpBike
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 194: // CTaskSimplePlayHandSignalAnim
    put<int>(obj, 0x1C, 0); // m_animId
    put<float>(obj, 0x20, 4.0f); // m_fBlendDelta
    obj[0x24] = 0; // m_useFatHands
    put<void*>(obj, 0x28, nullptr); // m_pLeftHand
    put<void*>(obj, 0x30, nullptr); // m_pRightHand
    break;
case 195: // CTaskSimpleRunAnim
    put<int>(obj, 0x1C, 0); // m_animGroup
    put<int>(obj, 0x20, 0); // m_animID
    put<float>(obj, 0x24, 4.0f); // m_fBlendDelta
    put<int>(obj, 0x28, 307); // m_iTaskType
    break;
case 196: // CTaskSimpleRunAnimLoopedMiddle
    put<int>(obj, 0x1C, 0); // m_animGroup
    put<int>(obj, 0x20, 0); // m_animID
    put<int>(obj, 0x24, 0); // m_flags
    put<void*>(obj, 0x28, str); // m_animName
    put<void*>(obj, 0x40, str); // m_animGroupName
    put<void*>(obj, 0x50, hier); // m_pAnimHierarchy
    put<float>(obj, 0x58, 4.0f); // m_fBlendDelta
    put<float>(obj, 0x64, 0.0f); // m_loopStartTime
    put<float>(obj, 0x68, 0.5f); // m_loopEndTime
    std::memset(obj + 0x70, 0, 12); // m_timer
    put<int>(obj, 0x7C, 307); // m_iTaskType
    break;
case 197: // CTaskSimpleRunNamedAnim
    put<void*>(obj, 0x19, str); // m_animName
    put<void*>(obj, 0x31, str); // m_animGroupName
    put<float>(obj, 0x44, 4.0f); // m_fBlendDelta
    put<void*>(obj, 0x48, hier); // m_pAnimHierarchy
    put<int>(obj, 0x50, 1000); // m_iTime
    std::memset(obj + 0x54, 0, 12); // m_timer
    putVec(obj, 0x60, 12.0f, 22.0f, 3.0f); // m_offsetAtEnd
    put<int>(obj, 0x6C, 0); // m_flags
    put<int>(obj, 0x70, 0); // m_animID
    break;
case 198: // CTaskSimpleRunTimedAnim
    put<int>(obj, 0x1C, 0); // m_animGroup
    put<int>(obj, 0x20, 0); // m_animID
    put<float>(obj, 0x24, 4.0f); // m_fBlendDelta
    put<int>(obj, 0x2C, 1000); // m_iDuration
    std::memset(obj + 0x30, 0, 12); // m_timer
    put<int>(obj, 0x3C, 307); // m_iTaskType
    break;
case 199: // CTaskSimpleShakeFist
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 200: // CTaskSimpleSitDown
    put<int>(obj, 0x10, 0); // m_sitOnStep
    obj[0x11] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 201: // CTaskSimpleSitIdle
    put<int>(obj, 0x10, 0); // m_sitOnStep
    obj[0x11] = 0; // m_bIsFinished
    put<int>(obj, 0x14, 1000); // m_iDuration
    put<void*>(obj, 0x18, assoc); // m_pAnim
    std::memset(obj + 0x20, 0, 12); // m_timer
    break;
case 202: // CTaskSimpleStandUp
    put<int>(obj, 0x10, 0); // m_sitOnStep
    obj[0x11] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 203: // CTaskSimpleThrowProjectile
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetEntity
    putVec(obj, 0x28, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    break;
case 204: // CTaskSimpleTired
    put<int>(obj, 0x10, 1000); // m_iDuration
    std::memset(obj + 0x14, 0, 12); // m_timer
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 205: // CTaskSimpleTurn180
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    break;
case 206: // CTaskSimpleUseGun
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bIsInControl
    obj[0x12] = 0; // m_bMoveControl
    obj[0x13] = 0; // m_bFiredGun
    obj[0x14] = 0; // m_bBlockedLOS
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecMoveCommand
    put<void*>(obj, 0x28, ent); // m_pTargetEntity
    putVec(obj, 0x30, 12.0f, 22.0f, 3.0f); // m_vecCoords
    put<void*>(obj, 0x40, assoc); // m_pAnim
    put<void*>(obj, 0x48, winfo); // m_pWeaponInfo
    put<int>(obj, 0x50, 0); // m_nBurstLength
    put<int16_t>(obj, 0x52, 0); // m_nBurstShots
    put<int>(obj, 0x54, 0); // m_nCountDownFrames
    obj[0x55] = 0; // m_armIkInUse
    obj[0x56] = 0; // m_lookIkInUse
    obj[0x57] = 0; // m_bAimImmediate
    break;
case 207: // CTaskSimpleBikeJacked
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x28, ent); // m_pTargetVehicle
    put<int>(obj, 0x30, 2); // m_iTargetDoor
    put<void*>(obj, 0x48, util); // m_pUtility
    break;
case 208: // CTaskSimpleCarAlign
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    putVec(obj, 0x28, 12.0f, 22.0f, 3.0f); // m_vTargetDoorPos
    put<int>(obj, 0x34, 2); // m_iTargetDoor
    put<void*>(obj, 0x38, util); // m_pUtility
    break;
case 209: // CTaskSimpleCarCloseDoorFromInside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 210: // CTaskSimpleCarCloseDoorFromOutside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 213: // CTaskSimpleCarGetIn
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x30, ent); // m_pTargetVehicle
    put<int>(obj, 0x38, 2); // m_iTargetDoor
    put<void*>(obj, 0x40, util); // m_pUtility
    break;
case 214: // CTaskSimpleCarGetOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    obj[0x20] = 0; // m_bIsUpsideDown
    put<void*>(obj, 0x28, ent); // m_pTargetVehicle
    put<int>(obj, 0x30, 2); // m_iTargetDoor
    put<void*>(obj, 0x38, util); // m_pUtility
    break;
case 215: // CTaskSimpleCarJumpOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x2C, 2); // m_iTargetDoor
    obj[0x30] = 0; // m_nDoorFlagsToClear
    obj[0x31] = 0; // m_nNumGettingInToClear
    put<void*>(obj, 0x38, util); // m_pUtility
    break;
case 216: // CTaskSimpleCarOpenDoorFromOutside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 217: // CTaskSimpleCarOpenLockedDoorFromOutside
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 218: // CTaskSimpleCarShuffle
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 220: // CTaskSimpleCarSlowDragPedOut
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 222: // CTaskSimpleCarWaitToSlowDown
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    put<int>(obj, 0x18, 2); // m_iTargetDoor
    break;
case 223: // CTaskSimpleHoldEntity
    put<void*>(obj, 0x10, ent); // m_pHoldEntity
    putVec(obj, 0x18, 12.0f, 22.0f, 3.0f); // m_vecAttachOffset
    put<int>(obj, 0x24, 0); // m_nBoneId
    obj[0x25] = 0; // m_nOrientateFlags
    put<float>(obj, 0x28, 0.0f); // m_fHeadingOffset
    put<int>(obj, 0x2C, 0); // m_nAnimId
    put<int>(obj, 0x30, 0); // m_nAnimGroup
    put<int>(obj, 0x34, 0); // m_nAnimFlags
    put<void*>(obj, 0x38, nullptr); // m_pAnimBlock
    put<void*>(obj, 0x40, hier); // m_pAnimHierarchy
    obj[0x48] = 0; // m_bIsFinished
    obj[0x49] = 0; // m_bIsFirstTime
    put<void*>(obj, 0x50, assoc); // m_pAnim
    break;
case 224: // CTaskSimplePickUpBike
    obj[0x10] = 0; // m_bIsFinished
    put<void*>(obj, 0x18, assoc); // m_pAnim
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    put<int>(obj, 0x28, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pUtility
    break;
case 233: // CTaskSimpleGangDriveBy
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bAnimsReferenced
    obj[0x12] = 0; // m_bSeatRHS
    obj[0x13] = 0; // m_bInRangeToShoot
    obj[0x14] = 0; // m_bInWeaponRange
    obj[0x15] = 0; // m_bReachedAbortRange
    obj[0x16] = 0; // m_bFromScriptCommand
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    obj[0x19] = 0; // m_nBurstShots
    put<int16_t>(obj, 0x1A, 0); // m_nDrivebyStyle
    obj[0x1B] = 0; // m_nFrequencyPercentage
    put<int>(obj, 0x1C, 0); // m_nFakeShootDirn
    put<int16_t>(obj, 0x1E, 0); // m_nAttackTimer
    put<int>(obj, 0x20, 0); // m_nLOSCheckTime
    obj[0x24] = 0; // m_bLOSBlocked
    put<float>(obj, 0x28, 10.0f); // m_fAbortRange
    put<int>(obj, 0x2C, 0); // m_nRequiredAnim
    put<int>(obj, 0x30, 0); // m_nRequiredAnimGroup
    put<void*>(obj, 0x38, assoc); // m_pAnim
    put<void*>(obj, 0x40, winfo); // m_pWeaponInfo
    put<void*>(obj, 0x48, ent); // m_pTargetEntity
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecCoords
    break;
case 234: // CTaskSimpleUseGun
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bIsInControl
    obj[0x12] = 0; // m_bMoveControl
    obj[0x13] = 0; // m_bFiredGun
    obj[0x14] = 0; // m_bBlockedLOS
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecMoveCommand
    put<void*>(obj, 0x28, ent); // m_pTargetEntity
    putVec(obj, 0x30, 12.0f, 22.0f, 3.0f); // m_vecCoords
    put<void*>(obj, 0x40, assoc); // m_pAnim
    put<void*>(obj, 0x48, winfo); // m_pWeaponInfo
    put<int>(obj, 0x50, 0); // m_nBurstLength
    put<int16_t>(obj, 0x52, 0); // m_nBurstShots
    put<int>(obj, 0x54, 0); // m_nCountDownFrames
    obj[0x55] = 0; // m_armIkInUse
    obj[0x56] = 0; // m_lookIkInUse
    obj[0x57] = 0; // m_bAimImmediate
    break;
case 236: // CTaskSimpleJetPack
    obj[0x10] = 0; // m_bIsFinished
    obj[0x14] = 0; // m_bSwitchedWeapons
    obj[0x15] = 0; // m_nThrustStop
    put<int16_t>(obj, 0x16, 0); // m_nThrustFwd
    put<float>(obj, 0x18, 0.0f); // m_fThrustStrafe
    put<float>(obj, 0x1C, 0.0f); // m_fThrustAngle
    putVec(obj, 0x38, 12.0f, 22.0f, 3.0f); // m_vecOldSpeed
    put<void*>(obj, 0x48, clump); // m_pJetPackClump
    put<void*>(obj, 0x50, assoc); // m_pAnim
    putVec(obj, 0x58, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<float>(obj, 0x64, 10.0f); // m_fCruiseHeight
    put<int>(obj, 0x68, 0); // m_nHoverTime
    put<int>(obj, 0x6C, 0); // m_nStartHover
    put<void*>(obj, 0x78, nullptr); // m_pFxSysL
    put<void*>(obj, 0x80, nullptr); // m_pFxSysR
    break;
case 237: // CTaskSimpleSwim
    obj[0x10] = 0; // m_bAddedIdleAnim
    obj[0x11] = 0; // m_bAnimsReferenced
    put<int16_t>(obj, 0x12, 0); // m_nSwimState
    put<int>(obj, 0x14, 191); // m_nSwimAnim
    put<float>(obj, 0x18, 1.0f); // m_fControlSpeed
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<void*>(obj, 0x28, ent); // m_pTargetPed
    put<float>(obj, 0x30, 0.0f); // m_fDiveAngle
    put<float>(obj, 0x34, 0.0f); // m_fRollAngle
    put<float>(obj, 0x38, 0.0f); // m_fPitchTorso
    put<float>(obj, 0x3C, 0.0f); // m_fRollTorso
    put<float>(obj, 0x40, 0.0f); // m_fDiveSurfaceSpeed
    put<int>(obj, 0x44, 0); // m_nLastParticleTime
    put<void*>(obj, 0x48, nullptr); // m_pClimbEnt
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x5C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x60, 0); // m_nEdgeSurfaceType
    put<float>(obj, 0x64, 0.0f); // fDistanceOffset
    put<float>(obj, 0x68, 0.0f); // m_fStopTimer
    put<int>(obj, 0x6C, 0); // m_nSwimTimer
    put<void*>(obj, 0x70, nullptr); // m_pFxSys
    obj[0x78] = 0; // m_playedDiveSplash
    break;
case 241: // CTaskGoToVehicleAndLean
    put<void*>(obj, 0x18, ent); // m_pVehicle
    put<int>(obj, 0x20, 1000); // m_time
    obj[0x24] = 0; // m_animsReferenced
    break;
case 242: // CTaskComplexDestroyCarArmed
    obj[0x18] = 0; // m_bNewTarget
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    putVec(obj, 0x34, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<float>(obj, 0x4C, 2.0f); // m_fAttackRange
    std::memset(obj + 0x50, 0, 12); // m_nShootTimer
    put<float>(obj, 0x54, 2.0f); // m_fArriveRange
    put<int>(obj, 0x6C, 0); // m_nDuckingConditions
    put<int>(obj, 0x70, 0); // m_nTimeToDuck
    put<int>(obj, 0x74, 0); // m_nPercentageDuckChance
    break;
case 243: // CTaskComplexDestroyCarMelee
    obj[0x18] = 0; // m_bAbortAtLeisure
    obj[0x19] = 0; // m_bNewTarget
    put<void*>(obj, 0x20, ent); // m_pTargetVehicle
    putVec(obj, 0x28, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<float>(obj, 0x34, 2.0f); // m_fAttackRange
    put<float>(obj, 0x38, 0.0f); // m_fAttackAngle
    put<float>(obj, 0x3C, 2.0f); // m_fArriveRange
    std::memset(obj + 0x44, 0, 12); // m_pauseTimer
    break;
case 252: // CTaskComplexPolicePursuit
    put<void*>(obj, 0x20, ped); // m_pCopPed
    put<void*>(obj, 0x28, ped); // m_pClosestPlayer
    break;
case 254: // CTaskComplexFollowNodeRoute
    putVec(obj, 0x18, 12.0f, 22.0f, 3.0f); // m_vTarget
    put<int>(obj, 0x24, 4); // m_iMoveState
    put<float>(obj, 0x28, 1.0f); // m_fTargetRadius
    put<float>(obj, 0x2C, 2.0f); // m_fSlowDownDistance
    put<void*>(obj, 0x38, route); // m_pNodeRoute
    put<void*>(obj, 0x40, route); // m_pPointRoute
    put<int>(obj, 0x50, 1000); // m_iTime
    std::memset(obj + 0x54, 0, 12); // m_timer
    break;
case 255: // CTaskComplexWalkRoundCar
    put<int>(obj, 0x18, 4); // m_iMoveState
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vTargetPos
    put<void*>(obj, 0x28, ent); // m_pVehicle
    put<void*>(obj, 0x30, route); // m_pPointRoute
    std::memset(obj + 0x38, 0, 12); // m_timer
    break;
case 256: // CTaskComplexWalkRoundObject
    put<int>(obj, 0x18, 4); // m_iMoveState
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vTargetPos
    put<void*>(obj, 0x30, route); // m_pPointRoute
    std::memset(obj + 0x38, 0, 12); // m_timer
    break;
case 257: // CTaskComplexWalkRoundCar
    put<int>(obj, 0x18, 4); // m_iMoveState
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vTargetPos
    put<void*>(obj, 0x28, ent); // m_pVehicle
    put<void*>(obj, 0x30, route); // m_pPointRoute
    std::memset(obj + 0x38, 0, 12); // m_timer
    break;
case 258: // CTaskComplexWalkRoundCar
    put<int>(obj, 0x18, 4); // m_iMoveState
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vTargetPos
    put<void*>(obj, 0x28, ent); // m_pVehicle
    put<void*>(obj, 0x30, route); // m_pPointRoute
    std::memset(obj + 0x38, 0, 12); // m_timer
    break;
case 267: // CTaskComplexWalkRoundCar
    put<int>(obj, 0x18, 4); // m_iMoveState
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vTargetPos
    put<void*>(obj, 0x28, ent); // m_pVehicle
    put<void*>(obj, 0x30, route); // m_pPointRoute
    std::memset(obj + 0x38, 0, 12); // m_timer
    break;
case 268: // CTaskComplexWalkRoundObject
    put<int>(obj, 0x18, 4); // m_iMoveState
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vTargetPos
    put<void*>(obj, 0x30, route); // m_pPointRoute
    std::memset(obj + 0x38, 0, 12); // m_timer
    break;
case 273: // CTaskComplexEnterCar
    put<void*>(obj, 0x18, ent); // m_pTargetVehicle
    put<int>(obj, 0x24, 2); // m_iTargetDoor
    put<int>(obj, 0x2C, 0); // m_iTargetSeat
    put<int>(obj, 0x34, 4); // m_iMoveState
    obj[0x38] = 0; // m_nNumGettingInSet
    putVec(obj, 0x3C, 12.0f, 22.0f, 3.0f); // m_vTargetDoorPos
    put<void*>(obj, 0x48, util); // m_pTaskUtilityLineUpPedWithCar
    obj[0x50] = 0; // m_bIsAborting
    obj[0x60] = 0; // m_nDoorFlagsSet
    break;
case 275: // CTaskComplexShuffleSeats
    put<void*>(obj, 0x18, ent); // m_pTargetVehicle
    put<int>(obj, 0x20, 10); // m_iStartDoor
    put<int>(obj, 0x24, 8); // m_iDestinationDoor
    putVec(obj, 0x28, 12.0f, 22.0f, 3.0f); // m_vTargetDoorPos
    put<void*>(obj, 0x38, util); // m_pTaskUtilityLineUpPedWithCar
    obj[0x40] = 0; // m_bIsAborting
    break;
case 277: // CTaskSimpleJetPack
    obj[0x10] = 0; // m_bIsFinished
    obj[0x14] = 0; // m_bSwitchedWeapons
    obj[0x15] = 0; // m_nThrustStop
    put<int16_t>(obj, 0x16, 0); // m_nThrustFwd
    put<float>(obj, 0x18, 0.0f); // m_fThrustStrafe
    put<float>(obj, 0x1C, 0.0f); // m_fThrustAngle
    putVec(obj, 0x38, 12.0f, 22.0f, 3.0f); // m_vecOldSpeed
    put<void*>(obj, 0x48, clump); // m_pJetPackClump
    put<void*>(obj, 0x50, assoc); // m_pAnim
    putVec(obj, 0x58, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<float>(obj, 0x64, 10.0f); // m_fCruiseHeight
    put<int>(obj, 0x68, 0); // m_nHoverTime
    put<int>(obj, 0x6C, 0); // m_nStartHover
    put<void*>(obj, 0x78, nullptr); // m_pFxSysL
    put<void*>(obj, 0x80, nullptr); // m_pFxSysR
    break;
case 281: // CTaskSimpleJetPack
    obj[0x10] = 0; // m_bIsFinished
    obj[0x14] = 0; // m_bSwitchedWeapons
    obj[0x15] = 0; // m_nThrustStop
    put<int16_t>(obj, 0x16, 0); // m_nThrustFwd
    put<float>(obj, 0x18, 0.0f); // m_fThrustStrafe
    put<float>(obj, 0x1C, 0.0f); // m_fThrustAngle
    putVec(obj, 0x38, 12.0f, 22.0f, 3.0f); // m_vecOldSpeed
    put<void*>(obj, 0x48, clump); // m_pJetPackClump
    put<void*>(obj, 0x50, assoc); // m_pAnim
    putVec(obj, 0x58, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<float>(obj, 0x64, 10.0f); // m_fCruiseHeight
    put<int>(obj, 0x68, 0); // m_nHoverTime
    put<int>(obj, 0x6C, 0); // m_nStartHover
    put<void*>(obj, 0x78, nullptr); // m_pFxSysL
    put<void*>(obj, 0x80, nullptr); // m_pFxSysR
    break;
case 285: // CTaskSimpleGoToPointFine
    break;
case 286: // CTaskSimpleGangDriveBy
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bAnimsReferenced
    obj[0x12] = 0; // m_bSeatRHS
    obj[0x13] = 0; // m_bInRangeToShoot
    obj[0x14] = 0; // m_bInWeaponRange
    obj[0x15] = 0; // m_bReachedAbortRange
    obj[0x16] = 0; // m_bFromScriptCommand
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    obj[0x19] = 0; // m_nBurstShots
    put<int16_t>(obj, 0x1A, 0); // m_nDrivebyStyle
    obj[0x1B] = 0; // m_nFrequencyPercentage
    put<int>(obj, 0x1C, 0); // m_nFakeShootDirn
    put<int16_t>(obj, 0x1E, 0); // m_nAttackTimer
    put<int>(obj, 0x20, 0); // m_nLOSCheckTime
    obj[0x24] = 0; // m_bLOSBlocked
    put<float>(obj, 0x28, 10.0f); // m_fAbortRange
    put<int>(obj, 0x2C, 0); // m_nRequiredAnim
    put<int>(obj, 0x30, 0); // m_nRequiredAnimGroup
    put<void*>(obj, 0x38, assoc); // m_pAnim
    put<void*>(obj, 0x40, winfo); // m_pWeaponInfo
    put<void*>(obj, 0x48, ent); // m_pTargetEntity
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecCoords
    break;
case 303: // CTaskSimpleJump
    putVec(obj, 0x10, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x1C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x20, 0); // m_nEdgeSurfaceType
    put<void*>(obj, 0x28, nullptr); // m_pClimbEnt
    obj[0x30] = 0; // m_bIsFinished
    put<void*>(obj, 0x38, assoc); // m_pAnim
    break;
case 309: // CTaskSimpleJump
    putVec(obj, 0x10, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x1C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x20, 0); // m_nEdgeSurfaceType
    put<void*>(obj, 0x28, nullptr); // m_pClimbEnt
    obj[0x30] = 0; // m_bIsFinished
    put<void*>(obj, 0x38, assoc); // m_pAnim
    break;
case 318: // CTaskSimpleGangDriveBy
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bAnimsReferenced
    obj[0x12] = 0; // m_bSeatRHS
    obj[0x13] = 0; // m_bInRangeToShoot
    obj[0x14] = 0; // m_bInWeaponRange
    obj[0x15] = 0; // m_bReachedAbortRange
    obj[0x16] = 0; // m_bFromScriptCommand
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    obj[0x19] = 0; // m_nBurstShots
    put<int16_t>(obj, 0x1A, 0); // m_nDrivebyStyle
    obj[0x1B] = 0; // m_nFrequencyPercentage
    put<int>(obj, 0x1C, 0); // m_nFakeShootDirn
    put<int16_t>(obj, 0x1E, 0); // m_nAttackTimer
    put<int>(obj, 0x20, 0); // m_nLOSCheckTime
    obj[0x24] = 0; // m_bLOSBlocked
    put<float>(obj, 0x28, 10.0f); // m_fAbortRange
    put<int>(obj, 0x2C, 0); // m_nRequiredAnim
    put<int>(obj, 0x30, 0); // m_nRequiredAnimGroup
    put<void*>(obj, 0x38, assoc); // m_pAnim
    put<void*>(obj, 0x40, winfo); // m_pWeaponInfo
    put<void*>(obj, 0x48, ent); // m_pTargetEntity
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecCoords
    break;
case 319: // CTaskSimpleGangDriveBy
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bAnimsReferenced
    obj[0x12] = 0; // m_bSeatRHS
    obj[0x13] = 0; // m_bInRangeToShoot
    obj[0x14] = 0; // m_bInWeaponRange
    obj[0x15] = 0; // m_bReachedAbortRange
    obj[0x16] = 0; // m_bFromScriptCommand
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    obj[0x19] = 0; // m_nBurstShots
    put<int16_t>(obj, 0x1A, 0); // m_nDrivebyStyle
    obj[0x1B] = 0; // m_nFrequencyPercentage
    put<int>(obj, 0x1C, 0); // m_nFakeShootDirn
    put<int16_t>(obj, 0x1E, 0); // m_nAttackTimer
    put<int>(obj, 0x20, 0); // m_nLOSCheckTime
    obj[0x24] = 0; // m_bLOSBlocked
    put<float>(obj, 0x28, 10.0f); // m_fAbortRange
    put<int>(obj, 0x2C, 0); // m_nRequiredAnim
    put<int>(obj, 0x30, 0); // m_nRequiredAnimGroup
    put<void*>(obj, 0x38, assoc); // m_pAnim
    put<void*>(obj, 0x40, winfo); // m_pWeaponInfo
    put<void*>(obj, 0x48, ent); // m_pTargetEntity
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecCoords
    break;
case 323: // CTaskSimpleRunNamedAnim
    put<void*>(obj, 0x19, str); // m_animName
    put<void*>(obj, 0x31, str); // m_animGroupName
    put<float>(obj, 0x44, 4.0f); // m_fBlendDelta
    put<void*>(obj, 0x48, hier); // m_pAnimHierarchy
    put<int>(obj, 0x50, 1000); // m_iTime
    std::memset(obj + 0x54, 0, 12); // m_timer
    putVec(obj, 0x60, 12.0f, 22.0f, 3.0f); // m_offsetAtEnd
    put<int>(obj, 0x6C, 0); // m_flags
    put<int>(obj, 0x70, 0); // m_animID
    break;
case 324: // CTaskComplexPolicePursuit
    put<void*>(obj, 0x20, ped); // m_pCopPed
    put<void*>(obj, 0x28, ped); // m_pClosestPlayer
    break;
case 325: // CTaskSimpleGangDriveBy
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bAnimsReferenced
    obj[0x12] = 0; // m_bSeatRHS
    obj[0x13] = 0; // m_bInRangeToShoot
    obj[0x14] = 0; // m_bInWeaponRange
    obj[0x15] = 0; // m_bReachedAbortRange
    obj[0x16] = 0; // m_bFromScriptCommand
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    obj[0x19] = 0; // m_nBurstShots
    put<int16_t>(obj, 0x1A, 0); // m_nDrivebyStyle
    obj[0x1B] = 0; // m_nFrequencyPercentage
    put<int>(obj, 0x1C, 0); // m_nFakeShootDirn
    put<int16_t>(obj, 0x1E, 0); // m_nAttackTimer
    put<int>(obj, 0x20, 0); // m_nLOSCheckTime
    obj[0x24] = 0; // m_bLOSBlocked
    put<float>(obj, 0x28, 10.0f); // m_fAbortRange
    put<int>(obj, 0x2C, 0); // m_nRequiredAnim
    put<int>(obj, 0x30, 0); // m_nRequiredAnimGroup
    put<void*>(obj, 0x38, assoc); // m_pAnim
    put<void*>(obj, 0x40, winfo); // m_pWeaponInfo
    put<void*>(obj, 0x48, ent); // m_pTargetEntity
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecCoords
    break;
case 331: // CTaskComplexLeaveCar
    put<void*>(obj, 0x18, ent); // m_pTargetVehicle
    put<int>(obj, 0x20, 2); // m_iTargetDoor
    put<void*>(obj, 0x30, util); // m_pTaskUtilityLineUpPedWithCar
    obj[0x38] = 0; // m_nDoorFlagsSet
    obj[0x39] = 0; // m_nNumGettingInSet
    break;
case 332: // CTaskSimpleJetPack
    obj[0x10] = 0; // m_bIsFinished
    obj[0x14] = 0; // m_bSwitchedWeapons
    obj[0x15] = 0; // m_nThrustStop
    put<int16_t>(obj, 0x16, 0); // m_nThrustFwd
    put<float>(obj, 0x18, 0.0f); // m_fThrustStrafe
    put<float>(obj, 0x1C, 0.0f); // m_fThrustAngle
    putVec(obj, 0x38, 12.0f, 22.0f, 3.0f); // m_vecOldSpeed
    put<void*>(obj, 0x48, clump); // m_pJetPackClump
    put<void*>(obj, 0x50, assoc); // m_pAnim
    putVec(obj, 0x58, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<float>(obj, 0x64, 10.0f); // m_fCruiseHeight
    put<int>(obj, 0x68, 0); // m_nHoverTime
    put<int>(obj, 0x6C, 0); // m_nStartHover
    put<void*>(obj, 0x78, nullptr); // m_pFxSysL
    put<void*>(obj, 0x80, nullptr); // m_pFxSysR
    break;
case 334: // CTaskSimpleSwim
    obj[0x10] = 0; // m_bAddedIdleAnim
    obj[0x11] = 0; // m_bAnimsReferenced
    put<int16_t>(obj, 0x12, 0); // m_nSwimState
    put<int>(obj, 0x14, 191); // m_nSwimAnim
    put<float>(obj, 0x18, 1.0f); // m_fControlSpeed
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<void*>(obj, 0x28, ent); // m_pTargetPed
    put<float>(obj, 0x30, 0.0f); // m_fDiveAngle
    put<float>(obj, 0x34, 0.0f); // m_fRollAngle
    put<float>(obj, 0x38, 0.0f); // m_fPitchTorso
    put<float>(obj, 0x3C, 0.0f); // m_fRollTorso
    put<float>(obj, 0x40, 0.0f); // m_fDiveSurfaceSpeed
    put<int>(obj, 0x44, 0); // m_nLastParticleTime
    put<void*>(obj, 0x48, nullptr); // m_pClimbEnt
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x5C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x60, 0); // m_nEdgeSurfaceType
    put<float>(obj, 0x64, 0.0f); // fDistanceOffset
    put<float>(obj, 0x68, 0.0f); // m_fStopTimer
    put<int>(obj, 0x6C, 0); // m_nSwimTimer
    put<void*>(obj, 0x70, nullptr); // m_pFxSys
    obj[0x78] = 0; // m_playedDiveSplash
    break;
case 337: // CTaskSimpleSwim
    obj[0x10] = 0; // m_bAddedIdleAnim
    obj[0x11] = 0; // m_bAnimsReferenced
    put<int16_t>(obj, 0x12, 0); // m_nSwimState
    put<int>(obj, 0x14, 191); // m_nSwimAnim
    put<float>(obj, 0x18, 1.0f); // m_fControlSpeed
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecTargetPos
    put<void*>(obj, 0x28, ent); // m_pTargetPed
    put<float>(obj, 0x30, 0.0f); // m_fDiveAngle
    put<float>(obj, 0x34, 0.0f); // m_fRollAngle
    put<float>(obj, 0x38, 0.0f); // m_fPitchTorso
    put<float>(obj, 0x3C, 0.0f); // m_fRollTorso
    put<float>(obj, 0x40, 0.0f); // m_fDiveSurfaceSpeed
    put<int>(obj, 0x44, 0); // m_nLastParticleTime
    put<void*>(obj, 0x48, nullptr); // m_pClimbEnt
    putVec(obj, 0x50, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x5C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x60, 0); // m_nEdgeSurfaceType
    put<float>(obj, 0x64, 0.0f); // fDistanceOffset
    put<float>(obj, 0x68, 0.0f); // m_fStopTimer
    put<int>(obj, 0x6C, 0); // m_nSwimTimer
    put<void*>(obj, 0x70, nullptr); // m_pFxSys
    obj[0x78] = 0; // m_playedDiveSplash
    break;
case 350: // CTaskSimpleGiveCPR
    put<void*>(obj, 0x18, accident); // m_pAccident
    put<void*>(obj, 0x20, assoc); // m_pAnim
    break;
case 364: // CTaskSimpleGoToPointFine
    break;
case 367: // CTaskSimpleUseGun
    obj[0x10] = 0; // m_bIsFinished
    obj[0x11] = 0; // m_bIsInControl
    obj[0x12] = 0; // m_bMoveControl
    obj[0x13] = 0; // m_bFiredGun
    obj[0x14] = 0; // m_bBlockedLOS
    obj[0x17] = 0; // m_nNextCommand
    put<int>(obj, 0x18, 0); // m_nLastCommand
    putVec(obj, 0x1C, 12.0f, 22.0f, 3.0f); // m_vecMoveCommand
    put<void*>(obj, 0x28, ent); // m_pTargetEntity
    putVec(obj, 0x30, 12.0f, 22.0f, 3.0f); // m_vecCoords
    put<void*>(obj, 0x40, assoc); // m_pAnim
    put<void*>(obj, 0x48, winfo); // m_pWeaponInfo
    put<int>(obj, 0x50, 0); // m_nBurstLength
    put<int16_t>(obj, 0x52, 0); // m_nBurstShots
    put<int>(obj, 0x54, 0); // m_nCountDownFrames
    obj[0x55] = 0; // m_armIkInUse
    obj[0x56] = 0; // m_lookIkInUse
    obj[0x57] = 0; // m_bAimImmediate
    break;
case 369: // CTaskComplexLeaveCarAsPassengerWait
    put<void*>(obj, 0x18, ent); // m_pTargetVehicle
    break;
case 370: // CTaskComplexPolicePursuit
    put<void*>(obj, 0x20, ped); // m_pCopPed
    put<void*>(obj, 0x28, ped); // m_pClosestPlayer
    break;
case 374: // CTaskSimpleGoTo
    put<int>(obj, 0x10, 4); // m_nMoveState
    putVec(obj, 0x14, 12.0f, 22.0f, 3.0f); // m_vecTarget
    put<float>(obj, 0x20, 1.0f); // m_fRadius
    break;
case 375: // CTaskComplexEnterCar
    put<void*>(obj, 0x18, ent); // m_pTargetVehicle
    put<int>(obj, 0x24, 2); // m_iTargetDoor
    put<int>(obj, 0x2C, 0); // m_iTargetSeat
    put<int>(obj, 0x34, 4); // m_iMoveState
    obj[0x38] = 0; // m_nNumGettingInSet
    putVec(obj, 0x3C, 12.0f, 22.0f, 3.0f); // m_vTargetDoorPos
    put<void*>(obj, 0x48, util); // m_pTaskUtilityLineUpPedWithCar
    obj[0x50] = 0; // m_bIsAborting
    obj[0x60] = 0; // m_nDoorFlagsSet
    break;
case 376: // CTaskComplexPolicePursuit
    put<void*>(obj, 0x20, ped); // m_pCopPed
    put<void*>(obj, 0x28, ped); // m_pClosestPlayer
    break;
case 377: // CTaskComplexWanderCop
    std::memset(obj + 0x40, 0, 12); // m_timer
    std::memset(obj + 0x60, 0, 12); // m_pursuitWaitTimer
    break;
case 378: // CTaskSimpleCarDrive
    put<void*>(obj, 0x10, ent); // m_pTargetVehicle
    put<void*>(obj, 0x20, util); // m_pUtility
    std::memset(obj + 0x28, 0, 12); // m_passengerTimer
    std::memset(obj + 0x64, 0, 12); // m_broadcastStolenCarTimer
    break;
case 380: // CTaskSimpleJump
    putVec(obj, 0x10, 12.0f, 22.0f, 3.0f); // m_vecEdge
    put<float>(obj, 0x1C, 0.0f); // m_fEdgeHeading
    put<int>(obj, 0x20, 0); // m_nEdgeSurfaceType
    put<void*>(obj, 0x28, nullptr); // m_pClimbEnt
    obj[0x30] = 0; // m_bIsFinished
    put<void*>(obj, 0x38, assoc); // m_pAnim
    break;
case 381: // CTaskInteriorSitAtDesk
    put<int>(obj, 0x10, 1000); // m_duration
    put<void*>(obj, 0x18, interior); // m_pInteriorInfo
    put<void*>(obj, 0x28, assoc); // m_pAnim
    std::memset(obj + 0x34, 0, 12); // m_taskTimer
    std::memset(obj + 0x40, 0, 12); // m_animTimer
    break;
case 386: // CTaskComplexUseEntryExit
    put<void*>(obj, 0x18, entryExit); // m_pEntryExit
    put<void*>(obj, 0x20, entryExit); // m_pTargetEntryExit
    break;
        default:
            break;
        }
        // Manual per-class state the generator cannot know.
        switch (entry) {
        case 56: case 57: case 155: case 156: case 285: case 364:
            // GoToPoint/Fine: target at the ped (finish path).
            putVec(obj, 0x14, 11.0f + iter, 21.0f + iter, 3.0f);
            break;
        case 73: case 162: // PlayerOnFoot
            put<int>(ped, 0x720, 0);
            break;
        case 252: case 324: case 370: case 376: // PolicePursuit
            put<int>(ped, 0x720, 0);
            wanted[0x18] = 1;
            put<void*>(wanted, 0x2B8, ped);
            break;
        default:
            break;
        }
    }

    // r12 z seeding: curated + stand-ins / branch choices in
    // the header triage note. Runs after curatedObjSide.
    void zObjSide(bool origSide, int iter, int entry) {
        (void)origSide;
        Side& s = o;
        unsigned char* obj = s.objBuf;
        unsigned char* ent = s.entBuf;
        unsigned char* ped = s.pedBuf;
        unsigned char* ab = s.animBuf;
        unsigned char* aux = s.auxBuf;
        const float ex = 10.0f + iter, ey = 20.0f + iter;
        // Vehicle model structure (modelInfo+0x90 was null).
        unsigned char* structure = ent + 0x2400;
        std::memset(structure, 0, 0x360);
        for (int i = 0; i < 15; ++i)
            putVec(structure, i * 12, 0.5f * (i % 3 - 1), 1.0f, 0.5f);
        unsigned char* model = aux + 0x400;
        put<void*>(model, 0x90, structure);
        put<int>(model, 0x6C, 0);
        put<float>(model, 0x70, 1.0f);
        put<float>(model, 0x74, 1.0f);
        model[0x7C] = 4;
        // Frame stand-in + IK rejection + occupants + col data.
        unsigned char* frame = ent + 0x3400;
        std::memset(frame, 0, 0x100);
        for (int base : {0x20, 0x60}) {
            put<float>(frame, base + 0x00, 1.0f);
            put<float>(frame, base + 0x14, 1.0f);
            put<float>(frame, base + 0x28, 1.0f);
            putVec(frame, base + 0x30, ex, ey, 3.0f);
        }
        put<void*>(frame, 0x08, frame);
        put<void*>(ab + 0x4080, 0x08, frame);
        for (unsigned char* buf : {ent, ped}) {
            for (int i = 0; i < 19; ++i)
                put<void*>(buf, 0x598 + i * 8, frame);
            buf[0x58E] |= 0x40; // bDontAcceptIKLookAts
        }
        put<void*>(s.intelBuf, 0x58, nullptr); // IK secondary slot
        for (int i = 0; i < 8; ++i)
            put<void*>(ent, 0x5A0 + i * 8, ped);
        unsigned char* col = aux + 0x800;
        unsigned char* colData = ent + 0x3600;
        unsigned char* spheres = ent + 0x3680;
        std::memset(colData, 0, 0x80);
        std::memset(spheres, 0, 0x80);
        put<void*>(col, 0x30, colData);
        put<int16_t>(colData, 0, 2);
        put<void*>(colData, 8, spheres);
        for (int i = 0; i < 4; ++i)
            put<float>(spheres, i * 0x14 + 0xC, 0.35f);
        put<float>(spheres, 0x30, 0.5f);
        // Identity quaternion in the frame-data stand-in
        // (ped+0x5D0 = aux+0x200, quat at +0x10).
        put<float>(aux + 0x200, 0x1C, 1.0f);
        switch (entry) {
        case 6: // ArrestPed: already finished
            obj[0x18] = 1;
            break;
        case 17: case 27: // CarForcePedOut / SlowDraggedOut:
            // no target vehicle -> early return
            put<void*>(obj, 0x10, nullptr);
            break;
        case 41: // DoHandSignal: initialised, no secondary
            obj[0x10] = 1;
            put<void*>(s.intelBuf, 0x50, nullptr);
            break;
        case 73: // PlayerOnFoot: non-player ped type
            ped[0x5A] = 4;
            ent[0x5A] = 4;
            break;
        case 92: // TriggerEvent: real event stand-in
            put<void*>(obj, 0x10, s.eventBuf);
            break;
        case 93: // TriggerLookAt: entity died -> return true
            put<void*>(obj, 0x10, nullptr);
            obj[0x38] = 1; // m_nonNullEntity
            break;
        case 194: // PlayHandSignalAnim StartAnim: hands set
            put<void*>(obj, 0x28, ab + 0x4180);
            put<void*>(obj, 0x30, ab + 0x4180);
            break;
        case 236: // JetPack ApplyRollAndPitch: identity quat
            // above; thrust zero
            put<float>(obj, 0x18, 0.0f);
            put<float>(obj, 0x1C, 0.0f);
            break;
        case 243: // DestroyCarMelee CalculateSearch: ped due
            // east of target -> attack angle -0, exact
            putVec(s.pedMat, 0x30, ex + 20.0f, ey, 3.0f);
            putVec(ped, 0x08, ex + 20.0f, ey, 3.0f);
            break;
        case 267: case 268: // CreateRouteTask: empty route
            put<int>(ab + 0x4500, 0, 0); // route size
            break;
        case 277: // JetPack DoJetPackEffect: no clump -> no fx
            put<void*>(ped, 0x20, nullptr);
            break;
        case 281: // JetPack DropJetPack: finished, no pickup
            obj[0x10] = 1;
            break;
        case 337: // Swim ProcessSwimAnims: idle added, anims
            // referenced, swim state 0 / anim 14 -> break
            obj[0x10] = 1;
            obj[0x11] = 1;
            put<int16_t>(obj, 0x12, 0);
            put<int>(obj, 0x14, 14);
            break;
        case 350: // GiveCPR ReviveDeadPed: already healed
            ped[0x585] |= 0x80;
            break;
        case 374: // GoTo SetUpIK: target at ped -> distSq <= 9
            putVec(obj, 0x14, ex, ey, 3.0f);
            break;
        case 386: // UseEntryExit: used, target = source
            obj[0x28] = 1;
            put<void*>(obj, 0x20, ab + 0x5100);
            break;
        default:
            break;
        }
    }

    // Triage r13 w seeding: z + gates/stand-ins for the 32
    // never-pass entries only (see header). Runs after
    // zObjSide; existing e/s/p/y/z cases untouched.
    void wObjSide(bool origSide, int iter, int entry) {
        (void)origSide; (void)iter;
        Side& s = o;
        unsigned char* obj = s.objBuf;
        unsigned char* ent = s.entBuf;
        unsigned char* ped = s.pedBuf;
        unsigned char* ab = s.animBuf;
        unsigned char* aux = s.auxBuf;
        // Generic: CPedIK embedded at ped+0x678 (m_pPed at
        // +0) was zero, so RotateTorso/PointGunAtPosition
        // wrote through a null ped (Swim/UseGun/GangDriveBy).
        put<void*>(ped, 0x678, ped);
        put<void*>(ent, 0x678, ent);
        // Frame-data stand-in (identity quat at +0x10, seeded
        // by zObjSide in aux+0x200) for torso/bone lanes.
        put<void*>(ped, 0x5A0, aux + 0x200);
        // Teleport/world gates (UseEntryExit): null moving
        // node + bIsStatic, as wave 9 triage r13.
        put<void*>(ped, 0xE0, nullptr);
        ped[0x28] |= 0x04;
        switch (entry) {
        case 24: case 25: // CarSetPedIn Driver/Passenger:
            // driver/occupant is the ped itself (no warp-out
            // of a second ped), warping in (utility nulled /
            // not processed), non-player (no crime report).
            put<void*>(ent, 0x5A0, ped);
            for (int i = 0; i < 4; ++i)
                put<void*>(ent, 0x5A8 + i * 8, ped);
            obj[entry == 24 ? 0x30 : 0x38] = 1; // warping
            put<int>(ped, 0x720, 4);
            break;
        case 26: // CarSetPedOut: knocked off bike + falling
            // out skips PositionPedOutOfCollision and the
            // velocity zeroing; no ped vehicle.
            obj[0x1F] = 1; // m_bKnockedOffBike
            obj[0x1E] = 1; // m_bFallingOutOfCar
            put<void*>(ped, 0x708, nullptr);
            break;
        case 41: // DoHandSignal: initialised (z) and the
            // secondary slot holds the terminating fake task
            // typed 426, so both on/off-screen paths return
            // without creating a task.
            put<int>(s.fakeTask, 0x18, 426);
            put<void*>(s.intelBuf, 0x50, s.fakeTask);
            break;
        case 67: // KillPedWithCar: ped far lateral of the
            // vehicle so the run-over/rammed branch is the
            // simple velocity copy; audio event gated off by
            // zeroed vehicle audio lane is left as seeded.
            putVec(s.pedMat, 0x30, 40.0f, 20.0f, 3.0f);
            putVec(ped, 0x08, 40.0f, 20.0f, 3.0f);
            break;
        case 73: // PlayerOnFoot: non-player ped type, so
            // GetPadFromPlayer returns null and ProcessPed
            // only stamps the frame counter. (Curated seeding
            // set ped type 0, z only changed entity type.)
            put<int>(ped, 0x720, 4);
            break;
        case 92: // TriggerEvent: event group full (16) with
            // no ped, so CEventGroup::Add returns nullptr
            // before cloning the generic-vtable event.
            put<void*>(s.intelBuf, 0xC8 + 0x08, nullptr);
            put<int>(s.intelBuf, 0xC8 + 0x10, 16);
            break;
        case 172: case 178: case 193: case 243:
        case 168: case 169: case 173: case 174: case 176:
        case 179: case 180: case 378: case 380: case 381:
            // StartAnim family + DestroyCarMelee: z seeding
            // already reaches BlendAnimation / the angle
            // store; w only widens lane normalisation (and
            // the atan2 source fix covers 243).
            break;
        case 194: // PlayHandSignalAnim StartAnim: hands are
            // the fixture association (z); anim id/group
            // small, blend delta set by curated seeding.
            put<int>(obj, 0x1C, 0);
            break;
        case 223: // HoldEntity SetPedPosition: no held
            // entity -> MakeAbortable + false, no bone
            // hierarchy walk.
            put<void*>(obj, 0x10, nullptr);
            break;
        case 233: // GangDriveBy AimGun: player ped with a
            // non-aim camera mode (TheCamera zeroed) returns
            // before the bone-position walk.
            put<int>(ped, 0x720, 0);
            break;
        case 234: // UseGun AimGun: player ped (no Say),
            // arm-IK flag set (no AbortIK), target vehicle.
            put<int>(ped, 0x720, 0);
            ped[0x698] |= 0x10;
            break;
        case 236: // JetPack ApplyRollAndPitch: ped flag
            // bits 0-1 set -> early return.
            ped[0x584] |= 0x01;
            break;
        case 237: // Swim ApplyRollAndPitch: generic CPedIK
            // seeding above; zero roll/pitch angles.
            put<float>(obj, 0x30, 0.0f);
            put<float>(obj, 0x34, 0.0f);
            put<float>(obj, 0x38, 0.0f);
            put<float>(obj, 0x3C, 0.0f);
            break;
        case 286: // GangDriveBy FireGun: player ped; the
            // muzzle/hierarchy walk still runs first, so
            // give the clump the fixture association list
            // head and a zero bone id lane.
            put<int>(ped, 0x720, 0);
            put<void*>(ped, 0x5C8, aux + 0x200);
            put<int>(aux + 0x200, 0x18, 0);
            break;
        case 303: // Jump HasPedHitHead: ped flag bit 4
            // (flags+0x28) -> false before the col walk.
            ped[0x28] |= 0x10;
            break;
        case 369: // LeaveCarAsPassengerWait: vehicle
            // occupants are the ped, door small.
            put<void*>(ent, 0x5A0, ped);
            for (int i = 0; i < 4; ++i)
                put<void*>(ent, 0x5A8 + i * 8, ped);
            break;
        case 374: // GoTo SetUpIK: IK latch already set
            // (m_nFlags bit 4) -> return after the on-screen
            // check; target at ped (z) as a second gate.
            obj[0x24] |= 0x10;
            break;
        case 386: // UseEntryExit: teleport gates above.
            break;
        default:
            break;
        }
        (void)ab;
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
        if (animO) std::memcpy(animO, animSavedO, sizeof animSavedO);
        if (animR) std::memcpy(animR, animSavedR, sizeof animSavedR);
        if (numAnimO) *numAnimO = numAnimSavedO;
        if (numAnimR) *numAnimR = numAnimSavedR;
        if (clumpOffO) *clumpOffO = clumpOffSavedO;
        if (clumpOffR) *clumpOffR = clumpOffSavedR;
        if (seqO) std::memcpy(seqO, seqSavedO, sizeof seqSavedO);
        if (seqR) std::memcpy(seqR, seqSavedR, sizeof seqSavedR);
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
    if (rel(v, s.pedMat, sizeof s.pedMat) >= 0) return 0x5001;
    if (rel(v, s.fakeTask, sizeof s.fakeTask) >= 0) return 0x5002;
    long ab = rel(v, s.animBuf, sizeof s.animBuf);
    if (ab >= 0) return 0x9000 + ab;
    return 0x7FFF; // heap/other, both sides must agree on class
}

// True when [p, p+n) is mapped; guards the heap-lane compare
// against wild addresses formed by scalar field pairs (wave 8;
// wave 10 lacked it -- r11 adapter crashes).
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
        } else if (!(nearO && nearR) && pa < 0 && pb < 0 &&
                   mapped(reinterpret_cast<const void*>(a), 0x1C) &&
                   mapped(reinterpret_cast<const void*>(b), 0x1C)) {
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
    // Per-field checks with tags (r11 diagnostic split).
    char tag[560];
    auto eq = [&](const char* field, long a, long b) {
        std::snprintf(tag, sizeof tag, "%s [rec.%s]", what, field);
        c.expectEq<long>(a, b, tag);
    };
    eq("d0", o.d0, r.d0);
    eq("clone", o.clone, r.clone);
    eq("type", o.type, r.type);
    eq("sub", o.sub, r.sub);
    eq("simple", o.simple, r.simple);
    eq("stop", o.stop, r.stop);
    eq("abort", o.abort, r.abort);
    eq("ser", o.ser, r.ser);
    eq("setsub", o.setsub, r.setsub);
    eq("createNext", o.createNext, r.createNext);
    eq("createFirst", o.createFirst, r.createFirst);
    eq("control", o.control, r.control);
    eq("abortPrio", o.abortPrio, r.abortPrio);
    eq("abortPedNull", o.abortPedNull, r.abortPedNull);
    eq("abortEventNull", o.abortEventNull, r.abortEventNull);
    for (int i = 0; i < 8; ++i) {
        eq("d0Seq", ptrClass(g.o, o.d0Seq[i]),
           ptrClass(g.r, r.d0Seq[i]));
        eq("stopSeq", ptrClass(g.o, o.stopSeq[i]),
           ptrClass(g.r, r.stopSeq[i]));
    }
}

// Shared-buffer compare for curated y cases: fixture lanes
// must match exactly; only vtable/function lanes and heap
// pointees (head compared, mincore-guarded) are normalised.
void expectNormShared(dt::Ctx& c, const unsigned char* obuf,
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
    Side& s = g.o;
    auto inShared = [&](uint64_t p) {
        return s.task.offsetOf(p) >= 0 || s.alloc.offsetOf(p) >= 0 ||
               s.point.offsetOf(p) >= 0 || s.node.offsetOf(p) >= 0 ||
               s.patrol.offsetOf(p) >= 0 ||
               relOff(p, s.entBuf, sizeof s.entBuf) >= 0 ||
               relOff(p, s.pedBuf, sizeof s.pedBuf) >= 0 ||
               relOff(p, s.objBuf, sizeof s.objBuf) >= 0 ||
               relOff(p, s.subBuf, sizeof s.subBuf) >= 0 ||
               relOff(p, s.intelBuf, sizeof s.intelBuf) >= 0 ||
               relOff(p, s.auxBuf, sizeof s.auxBuf) >= 0 ||
               relOff(p, s.matBuf, sizeof s.matBuf) >= 0 ||
               relOff(p, s.pedMat, sizeof s.pedMat) >= 0 ||
               relOff(p, s.fakeTask, sizeof s.fakeTask) >= 0 ||
               relOff(p, s.animBuf, sizeof s.animBuf) >= 0 ||
               relOff(p, s.eventBuf, sizeof s.eventBuf) >= 0 ||
               relOff(p, s.nodes, sizeof s.nodes) >= 0;
    };
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t a = get<uint64_t>(ob, off);
        uint64_t b = get<uint64_t>(rb, off);
        if (a == b) continue;
        if (off == 0) {
            put<uint64_t>(ob, off, 0xB000);
            put<uint64_t>(rb, off, 0xB000);
            continue;
        }
        if (g.wMode) {
            // Triage r13: heap association lanes carry an MTE
            // tag in the top byte on one side (wave 11 untag
            // precedent), so ptrLike rejected them and the
            // StartAnim m_pAnim lane failed raw in z mode.
            a &= 0x00FFFFFFFFFFFFFFULL;
            b &= 0x00FFFFFFFFFFFFFFULL;
            if (a == b) {
                put<uint64_t>(ob, off, 0xB005);
                put<uint64_t>(rb, off, 0xB005);
                continue;
            }
        }
        if (!ptrLike(a) || !ptrLike(b)) continue;
        const bool nearO = a > fo - 0x8000000 && a < fo + 0x8000000;
        const bool nearR = b > fr - 0x8000000 && b < fr + 0x8000000;
        if (inShared(a) || inShared(b)) {
            // z mode only: pool-slot pointer lanes compare by
            // pointee head (slot identity is allocator state).
            const bool poolA = s.task.offsetOf(a) >= 0 ||
                               s.alloc.offsetOf(a) >= 0 ||
                               s.point.offsetOf(a) >= 0 ||
                               s.node.offsetOf(a) >= 0 ||
                               s.patrol.offsetOf(a) >= 0;
            const bool poolB = s.task.offsetOf(b) >= 0 ||
                               s.alloc.offsetOf(b) >= 0 ||
                               s.point.offsetOf(b) >= 0 ||
                               s.node.offsetOf(b) >= 0 ||
                               s.patrol.offsetOf(b) >= 0;
            if (g.wMode && inShared(a) != inShared(b) &&
                mapped(reinterpret_cast<const void*>(a), 0x1C) &&
                mapped(reinterpret_cast<const void*>(b), 0x1C)) {
                // One side kept the fixture association, the
                // other allocated a heap / pool one
                // (StartAnim BlendAnimation): lane identity is
                // allocator state; pointee heads legitimately
                // differ (fixture animId -1), so mask only.
                put<uint64_t>(ob, off, 0xB006);
                put<uint64_t>(rb, off, 0xB006);
            } else if (g.zMode && poolA && poolB &&
                mapped(reinterpret_cast<const void*>(a), 0x1C) &&
                mapped(reinterpret_cast<const void*>(b), 0x1C)) {
                unsigned char ha[0x1C], hb[0x1C];
                std::memcpy(ha, reinterpret_cast<const void*>(a),
                            sizeof ha);
                std::memcpy(hb, reinterpret_cast<const void*>(b),
                            sizeof hb);
                std::memset(ha, 0, 8);
                std::memset(hb, 0, 8);
                c.expectMem(ha, hb, sizeof ha, what);
                put<uint64_t>(ob, off, 0xB004);
                put<uint64_t>(rb, off, 0xB004);
            }
            continue;
        }
        if (nearO && nearR) {
            put<uint64_t>(ob, off, 0xB002);
            put<uint64_t>(rb, off, 0xB002);
        } else if ((g.zMode || (!nearO && !nearR)) &&
                   mapped(reinterpret_cast<const void*>(a), 0x1C) &&
                   mapped(reinterpret_cast<const void*>(b), 0x1C)) {
            unsigned char ha[0x1C], hb[0x1C];
            std::memcpy(ha, reinterpret_cast<const void*>(a), sizeof ha);
            std::memcpy(hb, reinterpret_cast<const void*>(b), sizeof hb);
            std::memset(ha, 0, 8);
            std::memset(hb, 0, 8);
            if (g.wMode) {
                // Association list links (+8/+0x10) point at
                // per-side heap/fixture nodes; mask them, the
                // scalar head (ids/flags) is still compared.
                std::memset(ha + 8, 0, 16);
                std::memset(hb + 8, 0, 16);
            }
            c.expectMem(ha, hb, sizeof ha, what);
            put<uint64_t>(ob, off, 0xB003);
            put<uint64_t>(rb, off, 0xB003);
        }
    }
    c.expectMem(ob, rb, n, what);
}

void expectCuratedState(dt::Ctx& c, Guards& g, const void* fnO,
                        const void* fnR, int iter, const char* what) {
    char tag[560];
    auto tagged = [&](const char* buf) {
        std::snprintf(tag, sizeof tag, "%s [%s]", what, buf);
        return tag;
    };
    Side& s = g.o;
    expectNormShared(c, g.snap.objBuf, s.objBuf, 0xA8, g, fnO, fnR, -1, tagged("obj"));
    expectNormShared(c, g.snap.subBuf, s.subBuf, 0xA8, g, fnO, fnR, -1, tagged("sub"));
    expectNormShared(c, g.snap.pedBuf, s.pedBuf, sizeof g.snap.pedBuf, g, fnO, fnR, -1, tagged("ped"));
    expectNormShared(c, g.snap.entBuf, s.entBuf, sizeof g.snap.entBuf, g, fnO, fnR, -1, tagged("ent"));
    expectNormShared(c, g.snap.intelBuf, s.intelBuf, sizeof g.snap.intelBuf, g, fnO, fnR, -1, tagged("intel"));
    expectNormShared(c, g.snap.auxBuf, s.auxBuf, sizeof g.snap.auxBuf, g, fnO, fnR, -1, tagged("aux"));
    expectNormShared(c, g.snap.matBuf, s.matBuf, sizeof g.snap.matBuf, g, fnO, fnR, -1, tagged("mat"));
    expectNormShared(c, g.snap.pedMat, s.pedMat, sizeof g.snap.pedMat, g, fnO, fnR, -1, tagged("pedmat"));
    expectNormShared(c, g.snap.fakeTask, s.fakeTask, sizeof g.snap.fakeTask, g, fnO, fnR, -1, tagged("faketask"));
    expectNormShared(c, g.snap.eventBuf, s.eventBuf, sizeof g.snap.eventBuf, g, fnO, fnR, -1, tagged("event"));
    expectNormShared(c, g.snap.task, s.task.storage, sizeof g.snap.task, g, fnO, fnR, 0x33 + iter, tagged("taskpool"));
    expectNormShared(c, g.snap.alloc, s.alloc.storage, sizeof g.snap.alloc, g, fnO, fnR, 0x41 + iter, tagged("allocpool"));
    expectNormShared(c, g.snap.point, s.point.storage, sizeof g.snap.point, g, fnO, fnR, 0x31, tagged("pointpool"));
    expectNormShared(c, g.snap.node, s.node.storage, sizeof g.snap.node, g, fnO, fnR, 0x47, tagged("nodepool"));
    expectNormShared(c, g.snap.patrol, s.patrol.storage, sizeof g.snap.patrol, g, fnO, fnR, 0x59, tagged("patrolpool"));
    c.expectMem(g.snap.taskFlags, s.task.flags, sizeof g.snap.taskFlags, tagged("taskflags"));
    c.expectMem(g.snap.allocFlags, s.alloc.flags, sizeof g.snap.allocFlags, tagged("allocflags"));
    c.expectMem(g.snap.pointFlags, s.point.flags, sizeof g.snap.pointFlags, tagged("pointflags"));
    c.expectMem(g.snap.nodeFlags, s.node.flags, sizeof g.snap.nodeFlags, tagged("nodeflags"));
    c.expectMem(g.snap.patrolFlags, s.patrol.flags, sizeof g.snap.patrolFlags, tagged("patrolflags"));
    c.expectEq<int>(g.snap.taskFree, s.task.pool.freeIndex, tagged("taskfree"));
    c.expectEq<int>(g.snap.allocFree, s.alloc.pool.freeIndex, tagged("allocfree"));
    c.expectEq<int>(g.snap.pointFree, s.point.pool.freeIndex, tagged("pointfree"));
    c.expectEq<int>(g.snap.nodeFree, s.node.pool.freeIndex, tagged("nodefree"));
    c.expectEq<int>(g.snap.patrolFree, s.patrol.pool.freeIndex, tagged("patrolfree"));
    for (int i = 0; i < 12; ++i) {
        c.expectMem(g.snap.sharedFlags[i], s.sharedFlags[i], 64, tagged("sharedflags"));
        c.expectEq<int>(g.snap.sharedFree[i], s.shared[i].freeIndex, tagged("sharedfree"));
    }
    long nextO[64], nextR[64], refO[64], refR[64];
    for (int i = 0; i < 64; ++i) {
        nextO[i] = ptrClass(s, g.snap.nodes[i].next);
        nextR[i] = ptrClass(s, s.nodes[i].next);
        refO[i] = ptrClass(s, g.snap.nodes[i].ref);
        refR[i] = ptrClass(s, s.nodes[i].ref);
    }
    c.expectMem(nextO, nextR, sizeof nextO, tagged("refnext"));
    c.expectMem(refO, refR, sizeof refO, tagged("refref"));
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

// Curated y-case runner: shared Side o, one iteration.
void runEntryCurated(dt::Ctx& c, const Entry& e, Guards& g, int iter,
                     int entryIdx, bool z = false, bool w = false) {
    g.zMode = z || w;
    g.wMode = w;
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    void* ovt = c.origFn(e.vtable);
    void* rvt = c.revFn(e.vtable);
    static const int kAbortPrio[4] = {1, 0, 2, 1};
    void* retO = nullptr;
    void* retR = nullptr;
    Rec recO, recR;
    for (int side = 0; side < 2; ++side) {
        const bool origSide = side == 0;
        Side& s = g.o;
        g.resetCurated(iter, entryIdx);
        void* vt = origSide ? ovt : rvt;
        put<void*>(s.objBuf, 0,
                   vt ? static_cast<unsigned char*>(vt) + 0x10
                      : static_cast<void*>(g_fakeVtable));
        put<void*>(s.objBuf, 0x08, s.subBuf); // m_pParent
        put<void*>(s.objBuf, 0x10, s.subBuf); // m_pSubTask
        put<void*>(s.subBuf, 0x08, s.objBuf);
        g.curatedObjSide(origSide, iter, entryIdx);
        if (z || w) g.zObjSide(origSide, iter, entryIdx);
        if (w) g.wObjSide(origSide, iter, entryIdx);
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
        if (origSide) {
            retO = ret; recO = g_rec;
            g.snapshot();
        } else { retR = ret; recR = g_rec; }
    }
    // Entry 256 returns float (s0); the integer lane is
    // undefined, so z cases compare side effects only there.
    if (!(z && entryIdx == 256))
        c.expectEq<long>(ptrClass(g.o, retO), ptrClass(g.o, retR), e.sym);
    // Recording this-pointers are shared-buffer addresses, so
    // classify both records against Side o.
    {
        char tag[560];
        auto eq = [&](const char* field, long a, long b) {
            std::snprintf(tag, sizeof tag, "%s [rec.%s]", e.sym, field);
            c.expectEq<long>(a, b, tag);
        };
        eq("d0", recO.d0, recR.d0);
        eq("clone", recO.clone, recR.clone);
        eq("type", recO.type, recR.type);
        eq("sub", recO.sub, recR.sub);
        eq("simple", recO.simple, recR.simple);
        eq("stop", recO.stop, recR.stop);
        eq("abort", recO.abort, recR.abort);
        eq("ser", recO.ser, recR.ser);
        eq("setsub", recO.setsub, recR.setsub);
        eq("createNext", recO.createNext, recR.createNext);
        eq("createFirst", recO.createFirst, recR.createFirst);
        eq("control", recO.control, recR.control);
        eq("abortPrio", recO.abortPrio, recR.abortPrio);
        eq("abortPedNull", recO.abortPedNull, recR.abortPedNull);
        eq("abortEventNull", recO.abortEventNull, recR.abortEventNull);
        for (int i = 0; i < 8; ++i) {
            eq("d0Seq", ptrClass(g.o, recO.d0Seq[i]),
               ptrClass(g.o, recR.d0Seq[i]));
            eq("stopSeq", ptrClass(g.o, recO.stopSeq[i]),
               ptrClass(g.o, recR.stopSeq[i]));
        }
    }
    expectCuratedState(c, g, fnO, fnR, iter, e.sym);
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

// r11 curated y cases: 138 no-pass entries x iterations
// 1+2, shared-buffer curated seeding (see header note).
DT_TEST(tasks_wave10, tasks_w10_y_4_i1,
    "_ZN25CTaskSimpleAchieveHeading10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[4], g, 1, 4);
}

DT_TEST(tasks_wave10, tasks_w10_y_4_i2,
    "_ZN25CTaskSimpleAchieveHeading10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[4], g, 2, 4);
}

DT_TEST(tasks_wave10, tasks_w10_y_6_i1,
    "_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[6], g, 1, 6);
}

DT_TEST(tasks_wave10, tasks_w10_y_6_i2,
    "_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[6], g, 2, 6);
}

DT_TEST(tasks_wave10, tasks_w10_y_14_i1,
    "_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[14], g, 1, 14);
}

DT_TEST(tasks_wave10, tasks_w10_y_14_i2,
    "_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[14], g, 2, 14);
}

DT_TEST(tasks_wave10, tasks_w10_y_17_i1,
    "_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[17], g, 1, 17);
}

DT_TEST(tasks_wave10, tasks_w10_y_17_i2,
    "_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[17], g, 2, 17);
}

DT_TEST(tasks_wave10, tasks_w10_y_20_i1,
    "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[20], g, 1, 20);
}

DT_TEST(tasks_wave10, tasks_w10_y_20_i2,
    "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[20], g, 2, 20);
}

DT_TEST(tasks_wave10, tasks_w10_y_24_i1,
    "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[24], g, 1, 24);
}

DT_TEST(tasks_wave10, tasks_w10_y_24_i2,
    "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[24], g, 2, 24);
}

DT_TEST(tasks_wave10, tasks_w10_y_25_i1,
    "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[25], g, 1, 25);
}

DT_TEST(tasks_wave10, tasks_w10_y_25_i2,
    "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[25], g, 2, 25);
}

DT_TEST(tasks_wave10, tasks_w10_y_26_i1,
    "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[26], g, 1, 26);
}

DT_TEST(tasks_wave10, tasks_w10_y_26_i2,
    "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[26], g, 2, 26);
}

DT_TEST(tasks_wave10, tasks_w10_y_27_i1,
    "_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[27], g, 1, 27);
}

DT_TEST(tasks_wave10, tasks_w10_y_27_i2,
    "_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[27], g, 2, 27);
}

DT_TEST(tasks_wave10, tasks_w10_y_28_i1,
    "_ZN27CTaskSimpleCarSetTempAction10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[28], g, 1, 28);
}

DT_TEST(tasks_wave10, tasks_w10_y_28_i2,
    "_ZN27CTaskSimpleCarSetTempAction10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[28], g, 2, 28);
}

DT_TEST(tasks_wave10, tasks_w10_y_41_i1,
    "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[41], g, 1, 41);
}

DT_TEST(tasks_wave10, tasks_w10_y_41_i2,
    "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[41], g, 2, 41);
}

DT_TEST(tasks_wave10, tasks_w10_y_49_i1,
    "_ZN17CTaskSimpleFacial10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[49], g, 1, 49);
}

DT_TEST(tasks_wave10, tasks_w10_y_49_i2,
    "_ZN17CTaskSimpleFacial10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[49], g, 2, 49);
}

DT_TEST(tasks_wave10, tasks_w10_y_51_i1,
    "_ZN16CTaskSimpleFight10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[51], g, 1, 51);
}

DT_TEST(tasks_wave10, tasks_w10_y_51_i2,
    "_ZN16CTaskSimpleFight10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[51], g, 2, 51);
}

DT_TEST(tasks_wave10, tasks_w10_y_54_i1,
    "_ZN16CTaskSimpleGetUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[54], g, 1, 54);
}

DT_TEST(tasks_wave10, tasks_w10_y_54_i2,
    "_ZN16CTaskSimpleGetUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[54], g, 2, 54);
}

DT_TEST(tasks_wave10, tasks_w10_y_56_i1,
    "_ZN20CTaskSimpleGoToPoint10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[56], g, 1, 56);
}

DT_TEST(tasks_wave10, tasks_w10_y_56_i2,
    "_ZN20CTaskSimpleGoToPoint10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[56], g, 2, 56);
}

DT_TEST(tasks_wave10, tasks_w10_y_57_i1,
    "_ZN24CTaskSimpleGoToPointFine10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[57], g, 1, 57);
}

DT_TEST(tasks_wave10, tasks_w10_y_57_i2,
    "_ZN24CTaskSimpleGoToPointFine10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[57], g, 2, 57);
}

DT_TEST(tasks_wave10, tasks_w10_y_60_i1,
    "_ZN21CTaskSimpleHoldEntity10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[60], g, 1, 60);
}

DT_TEST(tasks_wave10, tasks_w10_y_60_i2,
    "_ZN21CTaskSimpleHoldEntity10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[60], g, 2, 60);
}

DT_TEST(tasks_wave10, tasks_w10_y_61_i1,
    "_ZN25CTaskSimpleHurtPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[61], g, 1, 61);
}

DT_TEST(tasks_wave10, tasks_w10_y_61_i2,
    "_ZN25CTaskSimpleHurtPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[61], g, 2, 61);
}

DT_TEST(tasks_wave10, tasks_w10_y_65_i1,
    "_ZN18CTaskSimpleJetPack10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[65], g, 1, 65);
}

DT_TEST(tasks_wave10, tasks_w10_y_65_i2,
    "_ZN18CTaskSimpleJetPack10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[65], g, 2, 65);
}

DT_TEST(tasks_wave10, tasks_w10_y_67_i1,
    "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[67], g, 1, 67);
}

DT_TEST(tasks_wave10, tasks_w10_y_67_i2,
    "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[67], g, 2, 67);
}

DT_TEST(tasks_wave10, tasks_w10_y_73_i1,
    "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[73], g, 1, 73);
}

DT_TEST(tasks_wave10, tasks_w10_y_73_i2,
    "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[73], g, 2, 73);
}

DT_TEST(tasks_wave10, tasks_w10_y_75_i1,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[75], g, 1, 75);
}

DT_TEST(tasks_wave10, tasks_w10_y_75_i2,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[75], g, 2, 75);
}

DT_TEST(tasks_wave10, tasks_w10_y_80_i1,
    "_ZN29CTaskSimpleSetPedAsAutoDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[80], g, 1, 80);
}

DT_TEST(tasks_wave10, tasks_w10_y_80_i2,
    "_ZN29CTaskSimpleSetPedAsAutoDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[80], g, 2, 80);
}

DT_TEST(tasks_wave10, tasks_w10_y_82_i1,
    "_ZN18CTaskSimpleSitDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[82], g, 1, 82);
}

DT_TEST(tasks_wave10, tasks_w10_y_82_i2,
    "_ZN18CTaskSimpleSitDown10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[82], g, 2, 82);
}

DT_TEST(tasks_wave10, tasks_w10_y_83_i1,
    "_ZN18CTaskSimpleSitIdle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[83], g, 1, 83);
}

DT_TEST(tasks_wave10, tasks_w10_y_83_i2,
    "_ZN18CTaskSimpleSitIdle10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[83], g, 2, 83);
}

DT_TEST(tasks_wave10, tasks_w10_y_86_i1,
    "_ZN18CTaskSimpleStandUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[86], g, 1, 86);
}

DT_TEST(tasks_wave10, tasks_w10_y_86_i2,
    "_ZN18CTaskSimpleStandUp10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[86], g, 2, 86);
}

DT_TEST(tasks_wave10, tasks_w10_y_88_i1,
    "_ZN15CTaskSimpleSwim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[88], g, 1, 88);
}

DT_TEST(tasks_wave10, tasks_w10_y_88_i2,
    "_ZN15CTaskSimpleSwim10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[88], g, 2, 88);
}

DT_TEST(tasks_wave10, tasks_w10_y_89_i1,
    "_ZN23CTaskSimpleThrowControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[89], g, 1, 89);
}

DT_TEST(tasks_wave10, tasks_w10_y_89_i2,
    "_ZN23CTaskSimpleThrowControl10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[89], g, 2, 89);
}

DT_TEST(tasks_wave10, tasks_w10_y_92_i1,
    "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[92], g, 1, 92);
}

DT_TEST(tasks_wave10, tasks_w10_y_92_i2,
    "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[92], g, 2, 92);
}

DT_TEST(tasks_wave10, tasks_w10_y_93_i1,
    "_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[93], g, 1, 93);
}

DT_TEST(tasks_wave10, tasks_w10_y_93_i2,
    "_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[93], g, 2, 93);
}

DT_TEST(tasks_wave10, tasks_w10_y_97_i1,
    "_ZN30CTaskSimpleWaitUntilPedIsInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[97], g, 1, 97);
}

DT_TEST(tasks_wave10, tasks_w10_y_97_i2,
    "_ZN30CTaskSimpleWaitUntilPedIsInCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[97], g, 2, 97);
}

DT_TEST(tasks_wave10, tasks_w10_y_109_i1,
    "_ZN31CTaskComplexEvasiveDiveAndGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[109], g, 1, 109);
}

DT_TEST(tasks_wave10, tasks_w10_y_109_i2,
    "_ZN31CTaskComplexEvasiveDiveAndGetUp13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[109], g, 2, 109);
}

DT_TEST(tasks_wave10, tasks_w10_y_110_i1,
    "_ZN23CTaskComplexFallToDeath13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[110], g, 1, 110);
}

DT_TEST(tasks_wave10, tasks_w10_y_110_i2,
    "_ZN23CTaskComplexFallToDeath13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[110], g, 2, 110);
}

DT_TEST(tasks_wave10, tasks_w10_y_149_i1,
    "_ZN17CTaskSimpleFacial13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[149], g, 1, 149);
}

DT_TEST(tasks_wave10, tasks_w10_y_149_i2,
    "_ZN17CTaskSimpleFacial13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[149], g, 2, 149);
}

DT_TEST(tasks_wave10, tasks_w10_y_150_i1,
    "_ZN15CTaskSimpleFall13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[150], g, 1, 150);
}

DT_TEST(tasks_wave10, tasks_w10_y_150_i2,
    "_ZN15CTaskSimpleFall13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[150], g, 2, 150);
}

DT_TEST(tasks_wave10, tasks_w10_y_153_i1,
    "_ZN22CTaskSimpleGangDriveBy13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[153], g, 1, 153);
}

DT_TEST(tasks_wave10, tasks_w10_y_153_i2,
    "_ZN22CTaskSimpleGangDriveBy13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[153], g, 2, 153);
}

DT_TEST(tasks_wave10, tasks_w10_y_155_i1,
    "_ZN20CTaskSimpleGoToPoint13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[155], g, 1, 155);
}

DT_TEST(tasks_wave10, tasks_w10_y_155_i2,
    "_ZN20CTaskSimpleGoToPoint13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[155], g, 2, 155);
}

DT_TEST(tasks_wave10, tasks_w10_y_156_i1,
    "_ZN24CTaskSimpleGoToPointFine13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[156], g, 1, 156);
}

DT_TEST(tasks_wave10, tasks_w10_y_156_i2,
    "_ZN24CTaskSimpleGoToPointFine13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[156], g, 2, 156);
}

DT_TEST(tasks_wave10, tasks_w10_y_158_i1,
    "_ZN21CTaskSimpleHoldEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[158], g, 1, 158);
}

DT_TEST(tasks_wave10, tasks_w10_y_158_i2,
    "_ZN21CTaskSimpleHoldEntity13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[158], g, 2, 158);
}

DT_TEST(tasks_wave10, tasks_w10_y_162_i1,
    "_ZN23CTaskSimplePlayerOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[162], g, 1, 162);
}

DT_TEST(tasks_wave10, tasks_w10_y_162_i2,
    "_ZN23CTaskSimplePlayerOnFoot13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[162], g, 2, 162);
}

DT_TEST(tasks_wave10, tasks_w10_y_164_i1,
    "_ZN15CTaskSimpleSwim13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[164], g, 1, 164);
}

DT_TEST(tasks_wave10, tasks_w10_y_164_i2,
    "_ZN15CTaskSimpleSwim13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[164], g, 2, 164);
}

DT_TEST(tasks_wave10, tasks_w10_y_167_i1,
    "_ZN17CTaskSimpleUseGun13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[167], g, 1, 167);
}

DT_TEST(tasks_wave10, tasks_w10_y_167_i2,
    "_ZN17CTaskSimpleUseGun13MakeAbortableEP4CPediPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[167], g, 2, 167);
}

DT_TEST(tasks_wave10, tasks_w10_y_168_i1,
    "_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[168], g, 1, 168);
}

DT_TEST(tasks_wave10, tasks_w10_y_168_i2,
    "_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[168], g, 2, 168);
}

DT_TEST(tasks_wave10, tasks_w10_y_169_i1,
    "_ZN16CTaskSimpleBeHit9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[169], g, 1, 169);
}

DT_TEST(tasks_wave10, tasks_w10_y_169_i2,
    "_ZN16CTaskSimpleBeHit9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[169], g, 2, 169);
}

DT_TEST(tasks_wave10, tasks_w10_y_170_i1,
    "_ZN27CTaskSimpleBeHitWhileMoving9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[170], g, 1, 170);
}

DT_TEST(tasks_wave10, tasks_w10_y_170_i2,
    "_ZN27CTaskSimpleBeHitWhileMoving9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[170], g, 2, 170);
}

DT_TEST(tasks_wave10, tasks_w10_y_172_i1,
    "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[172], g, 1, 172);
}

DT_TEST(tasks_wave10, tasks_w10_y_172_i2,
    "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[172], g, 2, 172);
}

DT_TEST(tasks_wave10, tasks_w10_y_173_i1,
    "_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[173], g, 1, 173);
}

DT_TEST(tasks_wave10, tasks_w10_y_173_i2,
    "_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[173], g, 2, 173);
}

DT_TEST(tasks_wave10, tasks_w10_y_174_i1,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[174], g, 1, 174);
}

DT_TEST(tasks_wave10, tasks_w10_y_174_i2,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[174], g, 2, 174);
}

DT_TEST(tasks_wave10, tasks_w10_y_175_i1,
    "_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[175], g, 1, 175);
}

DT_TEST(tasks_wave10, tasks_w10_y_175_i2,
    "_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[175], g, 2, 175);
}

DT_TEST(tasks_wave10, tasks_w10_y_176_i1,
    "_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[176], g, 1, 176);
}

DT_TEST(tasks_wave10, tasks_w10_y_176_i2,
    "_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[176], g, 2, 176);
}

DT_TEST(tasks_wave10, tasks_w10_y_177_i1,
    "_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[177], g, 1, 177);
}

DT_TEST(tasks_wave10, tasks_w10_y_177_i2,
    "_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[177], g, 2, 177);
}

DT_TEST(tasks_wave10, tasks_w10_y_178_i1,
    "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[178], g, 1, 178);
}

DT_TEST(tasks_wave10, tasks_w10_y_178_i2,
    "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[178], g, 2, 178);
}

DT_TEST(tasks_wave10, tasks_w10_y_179_i1,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[179], g, 1, 179);
}

DT_TEST(tasks_wave10, tasks_w10_y_179_i2,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[179], g, 2, 179);
}

DT_TEST(tasks_wave10, tasks_w10_y_180_i1,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[180], g, 1, 180);
}

DT_TEST(tasks_wave10, tasks_w10_y_180_i2,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[180], g, 2, 180);
}

DT_TEST(tasks_wave10, tasks_w10_y_181_i1,
    "_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[181], g, 1, 181);
}

DT_TEST(tasks_wave10, tasks_w10_y_181_i2,
    "_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[181], g, 2, 181);
}

DT_TEST(tasks_wave10, tasks_w10_y_182_i1,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[182], g, 1, 182);
}

DT_TEST(tasks_wave10, tasks_w10_y_182_i2,
    "_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[182], g, 2, 182);
}

DT_TEST(tasks_wave10, tasks_w10_y_183_i1,
    "_ZN28CTaskSimpleCarSlowDragPedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[183], g, 1, 183);
}

DT_TEST(tasks_wave10, tasks_w10_y_183_i2,
    "_ZN28CTaskSimpleCarSlowDragPedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[183], g, 2, 183);
}

DT_TEST(tasks_wave10, tasks_w10_y_185_i1,
    "_ZN14CTaskSimpleDie9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[185], g, 1, 185);
}

DT_TEST(tasks_wave10, tasks_w10_y_185_i2,
    "_ZN14CTaskSimpleDie9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[185], g, 2, 185);
}

DT_TEST(tasks_wave10, tasks_w10_y_186_i1,
    "_ZN22CTaskSimpleEvasiveDive9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[186], g, 1, 186);
}

DT_TEST(tasks_wave10, tasks_w10_y_186_i2,
    "_ZN22CTaskSimpleEvasiveDive9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[186], g, 2, 186);
}

DT_TEST(tasks_wave10, tasks_w10_y_187_i1,
    "_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[187], g, 1, 187);
}

DT_TEST(tasks_wave10, tasks_w10_y_187_i2,
    "_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[187], g, 2, 187);
}

DT_TEST(tasks_wave10, tasks_w10_y_188_i1,
    "_ZN15CTaskSimpleFall9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[188], g, 1, 188);
}

DT_TEST(tasks_wave10, tasks_w10_y_188_i2,
    "_ZN15CTaskSimpleFall9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[188], g, 2, 188);
}

DT_TEST(tasks_wave10, tasks_w10_y_189_i1,
    "_ZN16CTaskSimpleGetUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[189], g, 1, 189);
}

DT_TEST(tasks_wave10, tasks_w10_y_189_i2,
    "_ZN16CTaskSimpleGetUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[189], g, 2, 189);
}

DT_TEST(tasks_wave10, tasks_w10_y_190_i1,
    "_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[190], g, 1, 190);
}

DT_TEST(tasks_wave10, tasks_w10_y_190_i2,
    "_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[190], g, 2, 190);
}

DT_TEST(tasks_wave10, tasks_w10_y_191_i1,
    "_ZN18CTaskSimpleHitHead9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[191], g, 1, 191);
}

DT_TEST(tasks_wave10, tasks_w10_y_191_i2,
    "_ZN18CTaskSimpleHitHead9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[191], g, 2, 191);
}

DT_TEST(tasks_wave10, tasks_w10_y_192_i1,
    "_ZN21CTaskSimpleHoldEntity9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[192], g, 1, 192);
}

DT_TEST(tasks_wave10, tasks_w10_y_192_i2,
    "_ZN21CTaskSimpleHoldEntity9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[192], g, 2, 192);
}

DT_TEST(tasks_wave10, tasks_w10_y_193_i1,
    "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[193], g, 1, 193);
}

DT_TEST(tasks_wave10, tasks_w10_y_193_i2,
    "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[193], g, 2, 193);
}

DT_TEST(tasks_wave10, tasks_w10_y_194_i1,
    "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[194], g, 1, 194);
}

DT_TEST(tasks_wave10, tasks_w10_y_194_i2,
    "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[194], g, 2, 194);
}

DT_TEST(tasks_wave10, tasks_w10_y_195_i1,
    "_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[195], g, 1, 195);
}

DT_TEST(tasks_wave10, tasks_w10_y_195_i2,
    "_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[195], g, 2, 195);
}

DT_TEST(tasks_wave10, tasks_w10_y_196_i1,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[196], g, 1, 196);
}

DT_TEST(tasks_wave10, tasks_w10_y_196_i2,
    "_ZN30CTaskSimpleRunAnimLoopedMiddle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[196], g, 2, 196);
}

DT_TEST(tasks_wave10, tasks_w10_y_197_i1,
    "_ZN23CTaskSimpleRunNamedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[197], g, 1, 197);
}

DT_TEST(tasks_wave10, tasks_w10_y_197_i2,
    "_ZN23CTaskSimpleRunNamedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[197], g, 2, 197);
}

DT_TEST(tasks_wave10, tasks_w10_y_198_i1,
    "_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[198], g, 1, 198);
}

DT_TEST(tasks_wave10, tasks_w10_y_198_i2,
    "_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[198], g, 2, 198);
}

DT_TEST(tasks_wave10, tasks_w10_y_199_i1,
    "_ZN20CTaskSimpleShakeFist9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[199], g, 1, 199);
}

DT_TEST(tasks_wave10, tasks_w10_y_199_i2,
    "_ZN20CTaskSimpleShakeFist9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[199], g, 2, 199);
}

DT_TEST(tasks_wave10, tasks_w10_y_200_i1,
    "_ZN18CTaskSimpleSitDown9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[200], g, 1, 200);
}

DT_TEST(tasks_wave10, tasks_w10_y_200_i2,
    "_ZN18CTaskSimpleSitDown9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[200], g, 2, 200);
}

DT_TEST(tasks_wave10, tasks_w10_y_201_i1,
    "_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[201], g, 1, 201);
}

DT_TEST(tasks_wave10, tasks_w10_y_201_i2,
    "_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[201], g, 2, 201);
}

DT_TEST(tasks_wave10, tasks_w10_y_202_i1,
    "_ZN18CTaskSimpleStandUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[202], g, 1, 202);
}

DT_TEST(tasks_wave10, tasks_w10_y_202_i2,
    "_ZN18CTaskSimpleStandUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[202], g, 2, 202);
}

DT_TEST(tasks_wave10, tasks_w10_y_203_i1,
    "_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[203], g, 1, 203);
}

DT_TEST(tasks_wave10, tasks_w10_y_203_i2,
    "_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[203], g, 2, 203);
}

DT_TEST(tasks_wave10, tasks_w10_y_204_i1,
    "_ZN16CTaskSimpleTired9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[204], g, 1, 204);
}

DT_TEST(tasks_wave10, tasks_w10_y_204_i2,
    "_ZN16CTaskSimpleTired9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[204], g, 2, 204);
}

DT_TEST(tasks_wave10, tasks_w10_y_205_i1,
    "_ZN18CTaskSimpleTurn1809StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[205], g, 1, 205);
}

DT_TEST(tasks_wave10, tasks_w10_y_205_i2,
    "_ZN18CTaskSimpleTurn1809StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[205], g, 2, 205);
}

DT_TEST(tasks_wave10, tasks_w10_y_206_i1,
    "_ZN17CTaskSimpleUseGun9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[206], g, 1, 206);
}

DT_TEST(tasks_wave10, tasks_w10_y_206_i2,
    "_ZN17CTaskSimpleUseGun9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[206], g, 2, 206);
}

DT_TEST(tasks_wave10, tasks_w10_y_207_i1,
    "_ZN21CTaskSimpleBikeJacked14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[207], g, 1, 207);
}

DT_TEST(tasks_wave10, tasks_w10_y_207_i2,
    "_ZN21CTaskSimpleBikeJacked14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[207], g, 2, 207);
}

DT_TEST(tasks_wave10, tasks_w10_y_208_i1,
    "_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[208], g, 1, 208);
}

DT_TEST(tasks_wave10, tasks_w10_y_208_i2,
    "_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[208], g, 2, 208);
}

DT_TEST(tasks_wave10, tasks_w10_y_209_i1,
    "_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[209], g, 1, 209);
}

DT_TEST(tasks_wave10, tasks_w10_y_209_i2,
    "_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[209], g, 2, 209);
}

DT_TEST(tasks_wave10, tasks_w10_y_210_i1,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[210], g, 1, 210);
}

DT_TEST(tasks_wave10, tasks_w10_y_210_i2,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[210], g, 2, 210);
}

DT_TEST(tasks_wave10, tasks_w10_y_213_i1,
    "_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[213], g, 1, 213);
}

DT_TEST(tasks_wave10, tasks_w10_y_213_i2,
    "_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[213], g, 2, 213);
}

DT_TEST(tasks_wave10, tasks_w10_y_214_i1,
    "_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[214], g, 1, 214);
}

DT_TEST(tasks_wave10, tasks_w10_y_214_i2,
    "_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[214], g, 2, 214);
}

DT_TEST(tasks_wave10, tasks_w10_y_215_i1,
    "_ZN21CTaskSimpleCarJumpOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[215], g, 1, 215);
}

DT_TEST(tasks_wave10, tasks_w10_y_215_i2,
    "_ZN21CTaskSimpleCarJumpOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[215], g, 2, 215);
}

DT_TEST(tasks_wave10, tasks_w10_y_216_i1,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[216], g, 1, 216);
}

DT_TEST(tasks_wave10, tasks_w10_y_216_i2,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[216], g, 2, 216);
}

DT_TEST(tasks_wave10, tasks_w10_y_217_i1,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[217], g, 1, 217);
}

DT_TEST(tasks_wave10, tasks_w10_y_217_i2,
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[217], g, 2, 217);
}

DT_TEST(tasks_wave10, tasks_w10_y_218_i1,
    "_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[218], g, 1, 218);
}

DT_TEST(tasks_wave10, tasks_w10_y_218_i2,
    "_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[218], g, 2, 218);
}

DT_TEST(tasks_wave10, tasks_w10_y_220_i1,
    "_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[220], g, 1, 220);
}

DT_TEST(tasks_wave10, tasks_w10_y_220_i2,
    "_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[220], g, 2, 220);
}

DT_TEST(tasks_wave10, tasks_w10_y_222_i1,
    "_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[222], g, 1, 222);
}

DT_TEST(tasks_wave10, tasks_w10_y_222_i2,
    "_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[222], g, 2, 222);
}

DT_TEST(tasks_wave10, tasks_w10_y_223_i1,
    "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[223], g, 1, 223);
}

DT_TEST(tasks_wave10, tasks_w10_y_223_i2,
    "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[223], g, 2, 223);
}

DT_TEST(tasks_wave10, tasks_w10_y_224_i1,
    "_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[224], g, 1, 224);
}

DT_TEST(tasks_wave10, tasks_w10_y_224_i2,
    "_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[224], g, 2, 224);
}

DT_TEST(tasks_wave10, tasks_w10_y_233_i1,
    "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[233], g, 1, 233);
}

DT_TEST(tasks_wave10, tasks_w10_y_233_i2,
    "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[233], g, 2, 233);
}

DT_TEST(tasks_wave10, tasks_w10_y_234_i1,
    "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[234], g, 1, 234);
}

DT_TEST(tasks_wave10, tasks_w10_y_234_i2,
    "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[234], g, 2, 234);
}

DT_TEST(tasks_wave10, tasks_w10_y_236_i1,
    "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[236], g, 1, 236);
}

DT_TEST(tasks_wave10, tasks_w10_y_236_i2,
    "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[236], g, 2, 236);
}

DT_TEST(tasks_wave10, tasks_w10_y_237_i1,
    "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[237], g, 1, 237);
}

DT_TEST(tasks_wave10, tasks_w10_y_237_i2,
    "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[237], g, 2, 237);
}

DT_TEST(tasks_wave10, tasks_w10_y_241_i1,
    "_ZN23CTaskGoToVehicleAndLean13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[241], g, 1, 241);
}

DT_TEST(tasks_wave10, tasks_w10_y_241_i2,
    "_ZN23CTaskGoToVehicleAndLean13CalcTargetPosEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[241], g, 2, 241);
}

DT_TEST(tasks_wave10, tasks_w10_y_242_i1,
    "_ZN27CTaskComplexDestroyCarArmed32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[242], g, 1, 242);
}

DT_TEST(tasks_wave10, tasks_w10_y_242_i2,
    "_ZN27CTaskComplexDestroyCarArmed32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[242], g, 2, 242);
}

DT_TEST(tasks_wave10, tasks_w10_y_243_i1,
    "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[243], g, 1, 243);
}

DT_TEST(tasks_wave10, tasks_w10_y_243_i2,
    "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[243], g, 2, 243);
}

DT_TEST(tasks_wave10, tasks_w10_y_252_i1,
    "_ZN25CTaskComplexPolicePursuit12ClearPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[252], g, 1, 252);
}

DT_TEST(tasks_wave10, tasks_w10_y_252_i2,
    "_ZN25CTaskComplexPolicePursuit12ClearPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[252], g, 2, 252);
}

DT_TEST(tasks_wave10, tasks_w10_y_254_i1,
    "_ZN27CTaskComplexFollowNodeRoute16ComputePathNodesEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[254], g, 1, 254);
}

DT_TEST(tasks_wave10, tasks_w10_y_254_i2,
    "_ZN27CTaskComplexFollowNodeRoute16ComputePathNodesEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[254], g, 2, 254);
}

DT_TEST(tasks_wave10, tasks_w10_y_255_i1,
    "_ZN24CTaskComplexWalkRoundCar12ComputeRouteEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[255], g, 1, 255);
}

DT_TEST(tasks_wave10, tasks_w10_y_255_i2,
    "_ZN24CTaskComplexWalkRoundCar12ComputeRouteEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[255], g, 2, 255);
}

DT_TEST(tasks_wave10, tasks_w10_y_256_i1,
    "_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[256], g, 1, 256);
}

DT_TEST(tasks_wave10, tasks_w10_y_256_i2,
    "_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[256], g, 2, 256);
}

DT_TEST(tasks_wave10, tasks_w10_y_257_i1,
    "_ZN24CTaskComplexWalkRoundCar23ComputeRouteRoundBigCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[257], g, 1, 257);
}

DT_TEST(tasks_wave10, tasks_w10_y_257_i2,
    "_ZN24CTaskComplexWalkRoundCar23ComputeRouteRoundBigCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[257], g, 2, 257);
}

DT_TEST(tasks_wave10, tasks_w10_y_258_i1,
    "_ZN24CTaskComplexWalkRoundCar25ComputeRouteRoundSmallCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[258], g, 1, 258);
}

DT_TEST(tasks_wave10, tasks_w10_y_258_i2,
    "_ZN24CTaskComplexWalkRoundCar25ComputeRouteRoundSmallCarEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[258], g, 2, 258);
}

DT_TEST(tasks_wave10, tasks_w10_y_267_i1,
    "_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[267], g, 1, 267);
}

DT_TEST(tasks_wave10, tasks_w10_y_267_i2,
    "_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[267], g, 2, 267);
}

DT_TEST(tasks_wave10, tasks_w10_y_268_i1,
    "_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[268], g, 1, 268);
}

DT_TEST(tasks_wave10, tasks_w10_y_268_i2,
    "_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[268], g, 2, 268);
}

DT_TEST(tasks_wave10, tasks_w10_y_273_i1,
    "_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[273], g, 1, 273);
}

DT_TEST(tasks_wave10, tasks_w10_y_273_i2,
    "_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[273], g, 2, 273);
}

DT_TEST(tasks_wave10, tasks_w10_y_275_i1,
    "_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[275], g, 1, 275);
}

DT_TEST(tasks_wave10, tasks_w10_y_275_i2,
    "_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[275], g, 2, 275);
}

DT_TEST(tasks_wave10, tasks_w10_y_277_i1,
    "_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[277], g, 1, 277);
}

DT_TEST(tasks_wave10, tasks_w10_y_277_i2,
    "_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[277], g, 2, 277);
}

DT_TEST(tasks_wave10, tasks_w10_y_281_i1,
    "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[281], g, 1, 281);
}

DT_TEST(tasks_wave10, tasks_w10_y_281_i2,
    "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[281], g, 2, 281);
}

DT_TEST(tasks_wave10, tasks_w10_y_285_i1,
    "_ZN24CTaskSimpleGoToPointFine6FinishEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[285], g, 1, 285);
}

DT_TEST(tasks_wave10, tasks_w10_y_285_i2,
    "_ZN24CTaskSimpleGoToPointFine6FinishEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[285], g, 2, 285);
}

DT_TEST(tasks_wave10, tasks_w10_y_286_i1,
    "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[286], g, 1, 286);
}

DT_TEST(tasks_wave10, tasks_w10_y_286_i2,
    "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[286], g, 2, 286);
}

DT_TEST(tasks_wave10, tasks_w10_y_303_i1,
    "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[303], g, 1, 303);
}

DT_TEST(tasks_wave10, tasks_w10_y_303_i2,
    "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[303], g, 2, 303);
}

DT_TEST(tasks_wave10, tasks_w10_y_309_i1,
    "_ZN15CTaskSimpleJump6LaunchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[309], g, 1, 309);
}

DT_TEST(tasks_wave10, tasks_w10_y_309_i2,
    "_ZN15CTaskSimpleJump6LaunchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[309], g, 2, 309);
}

DT_TEST(tasks_wave10, tasks_w10_y_318_i1,
    "_ZN22CTaskSimpleGangDriveBy13LookForTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[318], g, 1, 318);
}

DT_TEST(tasks_wave10, tasks_w10_y_318_i2,
    "_ZN22CTaskSimpleGangDriveBy13LookForTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[318], g, 2, 318);
}

DT_TEST(tasks_wave10, tasks_w10_y_319_i1,
    "_ZN22CTaskSimpleGangDriveBy10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[319], g, 1, 319);
}

DT_TEST(tasks_wave10, tasks_w10_y_319_i2,
    "_ZN22CTaskSimpleGangDriveBy10ManageAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[319], g, 2, 319);
}

DT_TEST(tasks_wave10, tasks_w10_y_323_i1,
    "_ZN23CTaskSimpleRunNamedAnim17OffsetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[323], g, 1, 323);
}

DT_TEST(tasks_wave10, tasks_w10_y_323_i2,
    "_ZN23CTaskSimpleRunNamedAnim17OffsetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[323], g, 2, 323);
}

DT_TEST(tasks_wave10, tasks_w10_y_324_i1,
    "_ZN25CTaskComplexPolicePursuit14PersistPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[324], g, 1, 324);
}

DT_TEST(tasks_wave10, tasks_w10_y_324_i2,
    "_ZN25CTaskComplexPolicePursuit14PersistPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[324], g, 2, 324);
}

DT_TEST(tasks_wave10, tasks_w10_y_325_i1,
    "_ZN22CTaskSimpleGangDriveBy12PlayerTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[325], g, 1, 325);
}

DT_TEST(tasks_wave10, tasks_w10_y_325_i2,
    "_ZN22CTaskSimpleGangDriveBy12PlayerTargetEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[325], g, 2, 325);
}

DT_TEST(tasks_wave10, tasks_w10_y_331_i1,
    "_ZN20CTaskComplexLeaveCar24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[331], g, 1, 331);
}

DT_TEST(tasks_wave10, tasks_w10_y_331_i2,
    "_ZN20CTaskComplexLeaveCar24PrepareVehicleForPedExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[331], g, 2, 331);
}

DT_TEST(tasks_wave10, tasks_w10_y_332_i1,
    "_ZN18CTaskSimpleJetPack12ProcessAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[332], g, 1, 332);
}

DT_TEST(tasks_wave10, tasks_w10_y_332_i2,
    "_ZN18CTaskSimpleJetPack12ProcessAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[332], g, 2, 332);
}

DT_TEST(tasks_wave10, tasks_w10_y_334_i1,
    "_ZN15CTaskSimpleSwim16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[334], g, 1, 334);
}

DT_TEST(tasks_wave10, tasks_w10_y_334_i2,
    "_ZN15CTaskSimpleSwim16ProcessControlAIEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[334], g, 2, 334);
}

DT_TEST(tasks_wave10, tasks_w10_y_337_i1,
    "_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[337], g, 1, 337);
}

DT_TEST(tasks_wave10, tasks_w10_y_337_i2,
    "_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[337], g, 2, 337);
}

DT_TEST(tasks_wave10, tasks_w10_y_350_i1,
    "_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[350], g, 1, 350);
}

DT_TEST(tasks_wave10, tasks_w10_y_350_i2,
    "_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[350], g, 2, 350);
}

DT_TEST(tasks_wave10, tasks_w10_y_364_i1,
    "_ZN24CTaskSimpleGoToPointFine18SetBlendedMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[364], g, 1, 364);
}

DT_TEST(tasks_wave10, tasks_w10_y_364_i2,
    "_ZN24CTaskSimpleGoToPointFine18SetBlendedMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[364], g, 2, 364);
}

DT_TEST(tasks_wave10, tasks_w10_y_367_i1,
    "_ZN17CTaskSimpleUseGun11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[367], g, 1, 367);
}

DT_TEST(tasks_wave10, tasks_w10_y_367_i2,
    "_ZN17CTaskSimpleUseGun11SetMoveAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[367], g, 2, 367);
}

DT_TEST(tasks_wave10, tasks_w10_y_369_i1,
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[369], g, 1, 369);
}

DT_TEST(tasks_wave10, tasks_w10_y_369_i2,
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[369], g, 2, 369);
}

DT_TEST(tasks_wave10, tasks_w10_y_370_i1,
    "_ZN25CTaskComplexPolicePursuit10SetPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[370], g, 1, 370);
}

DT_TEST(tasks_wave10, tasks_w10_y_370_i2,
    "_ZN25CTaskComplexPolicePursuit10SetPursuitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[370], g, 2, 370);
}

DT_TEST(tasks_wave10, tasks_w10_y_374_i1,
    "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[374], g, 1, 374);
}

DT_TEST(tasks_wave10, tasks_w10_y_374_i2,
    "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[374], g, 2, 374);
}

DT_TEST(tasks_wave10, tasks_w10_y_375_i1,
    "_ZN20CTaskComplexEnterCar15SetVehicleFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[375], g, 1, 375);
}

DT_TEST(tasks_wave10, tasks_w10_y_375_i2,
    "_ZN20CTaskComplexEnterCar15SetVehicleFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[375], g, 2, 375);
}

DT_TEST(tasks_wave10, tasks_w10_y_376_i1,
    "_ZN25CTaskComplexPolicePursuit9SetWeaponEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[376], g, 1, 376);
}

DT_TEST(tasks_wave10, tasks_w10_y_376_i2,
    "_ZN25CTaskComplexPolicePursuit9SetWeaponEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[376], g, 2, 376);
}

DT_TEST(tasks_wave10, tasks_w10_y_377_i1,
    "_ZNK21CTaskComplexWanderCop18ShouldPursuePlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[377], g, 1, 377);
}

DT_TEST(tasks_wave10, tasks_w10_y_377_i2,
    "_ZNK21CTaskComplexWanderCop18ShouldPursuePlayerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[377], g, 2, 377);
}

DT_TEST(tasks_wave10, tasks_w10_y_378_i1,
    "_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[378], g, 1, 378);
}

DT_TEST(tasks_wave10, tasks_w10_y_378_i2,
    "_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[378], g, 2, 378);
}

DT_TEST(tasks_wave10, tasks_w10_y_380_i1,
    "_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[380], g, 1, 380);
}

DT_TEST(tasks_wave10, tasks_w10_y_380_i2,
    "_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[380], g, 2, 380);
}

DT_TEST(tasks_wave10, tasks_w10_y_381_i1,
    "_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[381], g, 1, 381);
}

DT_TEST(tasks_wave10, tasks_w10_y_381_i2,
    "_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[381], g, 2, 381);
}

DT_TEST(tasks_wave10, tasks_w10_y_386_i1,
    "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[386], g, 1, 386);
}

DT_TEST(tasks_wave10, tasks_w10_y_386_i2,
    "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[386], g, 2, 386);
}

// r12 z cases: 64 no-pass entries x iterations 1,2.
DT_TEST(tasks_wave10, tasks_w10_z_6_i1,
        "_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[6], g, 1, 6, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_6_i2,
        "_ZN20CTaskSimpleArrestPed10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[6], g, 2, 6, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_17_i1,
        "_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[17], g, 1, 17, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_17_i2,
        "_ZN25CTaskSimpleCarForcePedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[17], g, 2, 17, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_20_i1,
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[20], g, 1, 20, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_20_i2,
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[20], g, 2, 20, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_24_i1,
        "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[24], g, 1, 24, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_24_i2,
        "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[24], g, 2, 24, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_25_i1,
        "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[25], g, 1, 25, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_25_i2,
        "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[25], g, 2, 25, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_26_i1,
        "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[26], g, 1, 26, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_26_i2,
        "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[26], g, 2, 26, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_27_i1,
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[27], g, 1, 27, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_27_i2,
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[27], g, 2, 27, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_41_i1,
        "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[41], g, 1, 41, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_41_i2,
        "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[41], g, 2, 41, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_67_i1,
        "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[67], g, 1, 67, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_67_i2,
        "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[67], g, 2, 67, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_73_i1,
        "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[73], g, 1, 73, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_73_i2,
        "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[73], g, 2, 73, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_92_i1,
        "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[92], g, 1, 92, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_92_i2,
        "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[92], g, 2, 92, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_93_i1,
        "_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[93], g, 1, 93, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_93_i2,
        "_ZN24CTaskSimpleTriggerLookAt10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[93], g, 2, 93, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_172_i1,
        "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[172], g, 1, 172, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_172_i2,
        "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[172], g, 2, 172, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_175_i1,
        "_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[175], g, 1, 175, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_175_i2,
        "_ZN21CTaskSimpleCarFallOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[175], g, 2, 175, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_177_i1,
        "_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[177], g, 1, 177, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_177_i2,
        "_ZN20CTaskSimpleCarGetOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[177], g, 2, 177, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_178_i1,
        "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[178], g, 1, 178, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_178_i2,
        "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[178], g, 2, 178, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_181_i1,
        "_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[181], g, 1, 181, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_181_i2,
        "_ZN21CTaskSimpleCarShuffle9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[181], g, 2, 181, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_182_i1,
        "_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[182], g, 1, 182, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_182_i2,
        "_ZN30CTaskSimpleCarSlowBeDraggedOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[182], g, 2, 182, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_187_i1,
        "_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[187], g, 1, 187, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_187_i2,
        "_ZN22CTaskSimpleEvasiveStep9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[187], g, 2, 187, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_188_i1,
        "_ZN15CTaskSimpleFall9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[188], g, 1, 188, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_188_i2,
        "_ZN15CTaskSimpleFall9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[188], g, 2, 188, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_189_i1,
        "_ZN16CTaskSimpleGetUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[189], g, 1, 189, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_189_i2,
        "_ZN16CTaskSimpleGetUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[189], g, 2, 189, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_190_i1,
        "_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[190], g, 1, 190, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_190_i2,
        "_ZN18CTaskSimpleGiveCPR9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[190], g, 2, 190, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_191_i1,
        "_ZN18CTaskSimpleHitHead9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[191], g, 1, 191, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_191_i2,
        "_ZN18CTaskSimpleHitHead9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[191], g, 2, 191, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_193_i1,
        "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[193], g, 1, 193, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_193_i2,
        "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[193], g, 2, 193, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_194_i1,
        "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[194], g, 1, 194, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_194_i2,
        "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[194], g, 2, 194, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_195_i1,
        "_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[195], g, 1, 195, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_195_i2,
        "_ZN18CTaskSimpleRunAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[195], g, 2, 195, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_198_i1,
        "_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[198], g, 1, 198, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_198_i2,
        "_ZN23CTaskSimpleRunTimedAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[198], g, 2, 198, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_200_i1,
        "_ZN18CTaskSimpleSitDown9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[200], g, 1, 200, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_200_i2,
        "_ZN18CTaskSimpleSitDown9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[200], g, 2, 200, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_201_i1,
        "_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[201], g, 1, 201, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_201_i2,
        "_ZN18CTaskSimpleSitIdle9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[201], g, 2, 201, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_202_i1,
        "_ZN18CTaskSimpleStandUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[202], g, 1, 202, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_202_i2,
        "_ZN18CTaskSimpleStandUp9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[202], g, 2, 202, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_203_i1,
        "_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[203], g, 1, 203, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_203_i2,
        "_ZN26CTaskSimpleThrowProjectile9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[203], g, 2, 203, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_204_i1,
        "_ZN16CTaskSimpleTired9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[204], g, 1, 204, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_204_i2,
        "_ZN16CTaskSimpleTired9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[204], g, 2, 204, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_205_i1,
        "_ZN18CTaskSimpleTurn1809StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[205], g, 1, 205, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_205_i2,
        "_ZN18CTaskSimpleTurn1809StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[205], g, 2, 205, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_208_i1,
        "_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[208], g, 1, 208, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_208_i2,
        "_ZN19CTaskSimpleCarAlign14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[208], g, 2, 208, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_209_i1,
        "_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[209], g, 1, 209, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_209_i2,
        "_ZN33CTaskSimpleCarCloseDoorFromInside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[209], g, 2, 209, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_210_i1,
        "_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[210], g, 1, 210, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_210_i2,
        "_ZN34CTaskSimpleCarCloseDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[210], g, 2, 210, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_213_i1,
        "_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[213], g, 1, 213, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_213_i2,
        "_ZN19CTaskSimpleCarGetIn14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[213], g, 2, 213, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_214_i1,
        "_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[214], g, 1, 214, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_214_i2,
        "_ZN20CTaskSimpleCarGetOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[214], g, 2, 214, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_216_i1,
        "_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[216], g, 1, 216, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_216_i2,
        "_ZN33CTaskSimpleCarOpenDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[216], g, 2, 216, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_217_i1,
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[217], g, 1, 217, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_217_i2,
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[217], g, 2, 217, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_218_i1,
        "_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[218], g, 1, 218, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_218_i2,
        "_ZN21CTaskSimpleCarShuffle14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[218], g, 2, 218, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_220_i1,
        "_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[220], g, 1, 220, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_220_i2,
        "_ZN28CTaskSimpleCarSlowDragPedOut14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[220], g, 2, 220, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_222_i1,
        "_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[222], g, 1, 222, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_222_i2,
        "_ZN28CTaskSimpleCarWaitToSlowDown14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[222], g, 2, 222, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_223_i1,
        "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[223], g, 1, 223, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_223_i2,
        "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[223], g, 2, 223, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_224_i1,
        "_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[224], g, 1, 224, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_224_i2,
        "_ZN21CTaskSimplePickUpBike14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[224], g, 2, 224, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_233_i1,
        "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[233], g, 1, 233, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_233_i2,
        "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[233], g, 2, 233, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_234_i1,
        "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[234], g, 1, 234, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_234_i2,
        "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[234], g, 2, 234, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_236_i1,
        "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[236], g, 1, 236, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_236_i2,
        "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[236], g, 2, 236, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_237_i1,
        "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[237], g, 1, 237, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_237_i2,
        "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[237], g, 2, 237, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_243_i1,
        "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[243], g, 1, 243, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_243_i2,
        "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[243], g, 2, 243, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_256_i1,
        "_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[256], g, 1, 256, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_256_i2,
        "_ZN27CTaskComplexWalkRoundObject12ComputeRouteEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[256], g, 2, 256, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_267_i1,
        "_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[267], g, 1, 267, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_267_i2,
        "_ZN24CTaskComplexWalkRoundCar15CreateRouteTaskEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[267], g, 2, 267, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_268_i1,
        "_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[268], g, 1, 268, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_268_i2,
        "_ZNK27CTaskComplexWalkRoundObject15CreateRouteTaskEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[268], g, 2, 268, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_273_i1,
        "_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[273], g, 1, 273, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_273_i2,
        "_ZN20CTaskComplexEnterCar33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[273], g, 2, 273, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_275_i1,
        "_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[275], g, 1, 275, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_275_i2,
        "_ZN24CTaskComplexShuffleSeats33CreateTaskUtilityLineUpPedWithCarEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[275], g, 2, 275, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_277_i1,
        "_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[277], g, 1, 277, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_277_i2,
        "_ZN18CTaskSimpleJetPack15DoJetPackEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[277], g, 2, 277, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_281_i1,
        "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[281], g, 1, 281, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_281_i2,
        "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[281], g, 2, 281, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_286_i1,
        "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[286], g, 1, 286, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_286_i2,
        "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[286], g, 2, 286, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_303_i1,
        "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[303], g, 1, 303, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_303_i2,
        "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[303], g, 2, 303, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_337_i1,
        "_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[337], g, 1, 337, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_337_i2,
        "_ZN15CTaskSimpleSwim16ProcessSwimAnimsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[337], g, 2, 337, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_350_i1,
        "_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[350], g, 1, 350, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_350_i2,
        "_ZNK18CTaskSimpleGiveCPR13ReviveDeadPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[350], g, 2, 350, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_369_i1,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[369], g, 1, 369, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_369_i2,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[369], g, 2, 369, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_374_i1,
        "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[374], g, 1, 374, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_374_i2,
        "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[374], g, 2, 374, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_386_i1,
        "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[386], g, 1, 386, true);
}
DT_TEST(tasks_wave10, tasks_w10_z_386_i2,
        "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[386], g, 2, 386, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_24_i1,
        "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[24], g, 1, 24, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_24_i2,
        "_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[24], g, 2, 24, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_25_i1,
        "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[25], g, 1, 25, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_25_i2,
        "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[25], g, 2, 25, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_26_i1,
        "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[26], g, 1, 26, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_26_i2,
        "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[26], g, 2, 26, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_41_i1,
        "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[41], g, 1, 41, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_41_i2,
        "_ZN23CTaskSimpleDoHandSignal10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[41], g, 2, 41, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_67_i1,
        "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[67], g, 1, 67, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_67_i2,
        "_ZN25CTaskSimpleKillPedWithCar10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[67], g, 2, 67, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_73_i1,
        "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[73], g, 1, 73, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_73_i2,
        "_ZN23CTaskSimplePlayerOnFoot10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[73], g, 2, 73, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_92_i1,
        "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[92], g, 1, 92, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_92_i2,
        "_ZN23CTaskSimpleTriggerEvent10ProcessPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[92], g, 2, 92, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_168_i1,
        "_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[168], g, 1, 168, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_168_i2,
        "_ZN20CTaskSimpleArrestPed9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[168], g, 2, 168, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_169_i1,
        "_ZN16CTaskSimpleBeHit9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[169], g, 1, 169, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_169_i2,
        "_ZN16CTaskSimpleBeHit9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[169], g, 2, 169, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_172_i1,
        "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[172], g, 1, 172, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_172_i2,
        "_ZN19CTaskSimpleCarAlign9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[172], g, 2, 172, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_173_i1,
        "_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[173], g, 1, 173, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_173_i2,
        "_ZN33CTaskSimpleCarCloseDoorFromInside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[173], g, 2, 173, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_174_i1,
        "_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[174], g, 1, 174, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_174_i2,
        "_ZN34CTaskSimpleCarCloseDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[174], g, 2, 174, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_176_i1,
        "_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[176], g, 1, 176, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_176_i2,
        "_ZN19CTaskSimpleCarGetIn9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[176], g, 2, 176, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_178_i1,
        "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[178], g, 1, 178, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_178_i2,
        "_ZN21CTaskSimpleCarJumpOut9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[178], g, 2, 178, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_179_i1,
        "_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[179], g, 1, 179, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_179_i2,
        "_ZN33CTaskSimpleCarOpenDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[179], g, 2, 179, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_180_i1,
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[180], g, 1, 180, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_180_i2,
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[180], g, 2, 180, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_193_i1,
        "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[193], g, 1, 193, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_193_i2,
        "_ZN21CTaskSimplePickUpBike9StartAnimEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[193], g, 2, 193, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_194_i1,
        "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[194], g, 1, 194, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_194_i2,
        "_ZN29CTaskSimplePlayHandSignalAnim9StartAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[194], g, 2, 194, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_223_i1,
        "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[223], g, 1, 223, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_223_i2,
        "_ZN21CTaskSimpleHoldEntity14SetPedPositionEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[223], g, 2, 223, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_233_i1,
        "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[233], g, 1, 233, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_233_i2,
        "_ZN22CTaskSimpleGangDriveBy6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[233], g, 2, 233, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_234_i1,
        "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[234], g, 1, 234, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_234_i2,
        "_ZN17CTaskSimpleUseGun6AimGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[234], g, 2, 234, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_236_i1,
        "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[236], g, 1, 236, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_236_i2,
        "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[236], g, 2, 236, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_237_i1,
        "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[237], g, 1, 237, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_237_i2,
        "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[237], g, 2, 237, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_243_i1,
        "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[243], g, 1, 243, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_243_i2,
        "_ZN27CTaskComplexDestroyCarMelee32CalculateSearchPositionAndRangesEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[243], g, 2, 243, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_286_i1,
        "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[286], g, 1, 286, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_286_i2,
        "_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[286], g, 2, 286, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_303_i1,
        "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[303], g, 1, 303, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_303_i2,
        "_ZN15CTaskSimpleJump13HasPedHitHeadEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[303], g, 2, 303, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_369_i1,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[369], g, 1, 369, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_369_i2,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait27SetPedInZerothPassengerSeatEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[369], g, 2, 369, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_374_i1,
        "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[374], g, 1, 374, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_374_i2,
        "_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[374], g, 2, 374, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_378_i1,
        "_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[378], g, 1, 378, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_378_i2,
        "_ZN19CTaskSimpleCarDrive25StartAnimDoorCloseRollingEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[378], g, 2, 378, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_380_i1,
        "_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[380], g, 1, 380, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_380_i2,
        "_ZN15CTaskSimpleJump15StartLaunchAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[380], g, 2, 380, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_381_i1,
        "_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[381], g, 1, 381, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_381_i2,
        "_ZN22CTaskInteriorSitAtDesk21StartRandomOneOffAnimEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[381], g, 2, 381, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_386_i1,
        "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[386], g, 1, 386, true, true);
}
DT_TEST(tasks_wave10, tasks_w10_w_386_i2,
        "_ZN24CTaskComplexUseEntryExit12UseEntryExitEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntryCurated(c, kEntries[386], g, 2, 386, true, true);
}
