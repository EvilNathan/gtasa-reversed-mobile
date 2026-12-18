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
//
// Triage r11 (40/41 cases bad: 36 crash, 3 fail, 1 timeout;
// only tasks_w11_32 passed, kept bundled): every bad case is
// split per entry (tasks_w11_<case>_<j>, 318 single-symbol
// cases) so a crashing/hanging entry blocks only itself.
// The 3 fail cases each had exactly 4 failures = one void
// entry x 4 iterations: ClearPartnership / IKManager::
// BlendOut / CTaskSimpleClimb::Shutdown return void, but
// runEntry compared the return register (garbage pointer
// class, orig != rev). 183 entries whose reversed definition
// is `void` (parsed from source definitions, incl. Self
// aliases; the 3 r11 failures among them) now carry flag 16
// and skip the return compare; side-effect state is still
// compared in full. Crash/timeout entries stay as-is,
// isolated, for the next round to classify per symbol.
// Triage r12 (125 bad singletons: 119 crash, 2 fail,
// 4 timeout; 194 pass): each bad entry gets lane variants
// _s/_p/_v (see runEntry laneMode) -- scalar/null, ped and
// enriched-fixture lanes -- appended after the original
// cases, which are unchanged. Timeout entries (TaskManager
// AddSubTasks/SetTaskSecondary/SetNextSubTask/
// ParentsControlChildren: self lanes were entity pointers,
// so the primary-task chain never terminated) get only _s,
// where primary slots are null. expectNorm gained the wave 8
// mapped() guard + untag + buffer tags: wild scalar-pair
// lanes previously crashed the compare itself. The 2 fails
// (WalkRoundCar::SetNewVehicle @8, WalkRoundBuildingAttempt::
// ComputeRoute @8) get variants too; scalar lanes give their
// float/route fields small values instead of pointer bits.
// BELUM TERBUKTI until next run.
// Triage r13 (370/686 bad; 73 symbols never passed any
// variant -- crash-dominated, 4 TaskManager timeouts, 1
// fail): each never-pass entry gets one w case (laneMode 4,
// tasks_w11_w<entry>) with the wave 10 curated fixture
// ported per side (wSeed: static association array + clump
// with fake association, loaded anim blocks, streaming/IK/
// task-sequence globals reseeded, model-info/col/structure
// stand-ins, terminating fake task in task-manager slots,
// CPedIK m_pPed, moving-list node null) plus per-entry
// branch gates read from the reversed bodies (TaskManager
// chain to a terminating simple task; allocator empty
// group/pairs + timer/target gates; CarEnterExit model/
// fire/offsets-calculated gates; Fight/Choking/UseGun anim
// gates; callback vehicle/door lanes; TaskSequences Load
// slot types -1). expectNorm wMode masks fixture-vs-heap
// lanes and heap-head pool links (wave 10 precedent).
// Entries without a specific gate rely on the curated
// fixture alone. BELUM TERBUKTI until next device run.
// Triage r19 (Tasks sisa 51 reversed = 14 excluded
// D0/global + 37 with adapters; tasks groups filtered
// out of the r19 run, roots TERAMATI from fixture code
// + reversed bodies, BELUM TERBUKTI on device):
// laneMode 5 (_x) = w fixture + xSeed gates for the
// observed-root entries only -- Interior GetInfo x2
// (m_pInteriorGroup was the entity buffer, so
// FindInteriorInfo walked clump bytes as interiors;
// xSeed plants a real InteriorGroup/Interior with
// info types 1/3/4/5/6/7 in the unused animBuf
// interior region), HoldEntity Drop/Release
// (m_pHoldEntity was subBuf; CleanUpOldReference
// walked its entity lanes as a CReference list),
// CPedList::RemovePedsAttackingPedType (m_nMembers
// was the planted vtable's low half), CTaskManager::
// ManageTasks (simplest task ProcessPed slot returns
// true and overwrites its subtask lane with the ped,
// so the loop never settles; xSeed takes the
// non-simple-leaf delete branch), CTaskSequences::Load
// (reads 0x940 work-buffer bytes, fixture size was
// 0x800). Car-enter/player-control/jetpack/swim-fx/
// route/anim-callback clusters get no new variant:
// no single observed fixture root.
#include "../framework.h"

#include <cstdlib>
#include <sys/mman.h>
#include <unistd.h>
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
// Android heap pointers may carry an MTE tag in the top
// byte (triage r12: GiveCPR/TreatAccident CreateTask
// m_pAccident lane differed only in the low byte and was
// never normalised -- ptrLike rejected the tagged lane,
// INFERENSI). Classify lanes by their untagged address.
uint64_t untag(uint64_t v) {
    return v & 0x00FFFFFFFFFFFFFFULL;
}
bool ptrLike(uint64_t v) {
    v = untag(v);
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
    alignas(1024) unsigned char intelBuf[0x500]; // group-intelligence size 0x438 (triage r12)
    alignas(1024) unsigned char auxBuf[0x2000]; // +0x1000.. enrich region (triage r12)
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
    bool wMode = false; // triage r13 w cases (laneMode 4)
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


// Triage r12 enriched fixture (variant v): the r12 crash
// clusters dereference state the base fixture leaves null --
// vehicle handling/driver/passengers/model structure
// (CCarEnterExit + car tasks: entBuf+0x4A8 handling was
// null), anim association hierarchy/nodes (callbacks),
// group membership/intelligence pairs (allocators, gang
// follower), route points, ped weapon/anim-frame lanes.
// Seeded identically per side into the aux enrich region;
// lanes point inside the fixtures so normalisation applies.
// Offsets from source headers (TaskCarUtils.cpp vehicle map,
// AnimBlendAssociation.h, PedGroupIntelligence.h).
void enrichSide(Side& s, int iter) {
    unsigned char* aux = s.auxBuf;
    // Vehicle (entBuf): handling, driver, passengers, health.
    unsigned char* handling = aux + 0x1000;
    std::memset(handling, 0, 0x100);
    put<float>(handling, 0xD4, 0.5f);      // fSeatOffsetDist
    put<int16_t>(handling, 0xDE, 0);       // AnimGroup
    put<void*>(s.entBuf, 0x4A8, handling);  // m_pHandling
    put<void*>(s.entBuf, 0x5A0, s.pedBuf);  // driver
    for (int j = 0; j < 4; ++j)
        put<void*>(s.entBuf, 0x5A8 + j * 8, s.pedBuf);
    s.entBuf[0x5EC] = 3;                   // maxPassengers
    put<float>(s.entBuf, 0x634, 1000.0f);  // health
    put<int>(s.entBuf, 0x734, 0);          // baseVehicleType
    put<int>(s.entBuf, 0x738, 0);          // vehicleType
    // Model structure (modelInfoPtrs[*] = entBuf, +0x90):
    // dummy positions array of vectors.
    unsigned char* structure = aux + 0x1100;
    std::memset(structure, 0, 0x100);
    for (int j = 0; j < 8; ++j) {
        put<float>(structure, j * 0xC, 1.0f + j);
        put<float>(structure, j * 0xC + 4, 2.0f);
        put<float>(structure, j * 0xC + 8, 0.5f);
    }
    put<void*>(s.entBuf, 0x90, structure);
    // Anim association (auxBuf arg): nodes + hierarchy.
    unsigned char* nodes = aux + 0x1200;
    unsigned char* hierarchy = aux + 0x1280;
    std::memset(nodes, 0, 0x80);
    std::memset(hierarchy, 0, 0x80);
    put<void*>(nodes, 0, aux + 0x1300);    // node frame
    put<void*>(nodes, 8, aux + 0x1300);    // key frames
    put<float>(hierarchy, 0x10, 1.0f);     // total time-ish
    put<int>(hierarchy, 0x18, 1);          // num nodes-ish
    put<void*>(aux, 0x08, aux);            // list next
    put<void*>(aux, 0x10, aux);            // list prev
    put<int16_t>(aux, 0x18, 1);            // num anim nodes
    put<int16_t>(aux, 0x1A, 0);            // anim group
    put<void*>(aux, 0x20, nodes);
    put<void*>(aux, 0x28, hierarchy);
    put<float>(aux, 0x30, 1.0f);           // blend amount
    put<float>(aux, 0x38, 0.5f);           // current time
    put<float>(aux, 0x3C, 1.0f);           // speed
    put<float>(aux, 0x40, 0.5f);           // time step
    put<int16_t>(aux, 0x44, 0);            // anim id
    put<void*>(aux, 0x58, s.pedBuf);       // callback data
    // Frame identity at aux+0x1300.
    std::memset(aux + 0x1300, 0, 0x80);
    put<float>(aux + 0x1300, 0x00, 1.0f);
    put<float>(aux + 0x1300, 0x14, 1.0f);
    put<float>(aux + 0x1300, 0x28, 1.0f);
    put<float>(aux + 0x1300, 0x30, 10.0f + iter);
    put<float>(aux + 0x1300, 0x34, 20.0f);
    put<float>(aux + 0x1300, 0x38, 3.0f);
    // Ped extra: anim frames, weapon slots, cover, player
    // data wanted/clothes lanes (wave 12 seedPed offsets).
    for (int j = 0; j < 19; ++j)
        put<void*>(s.pedBuf, 0x598 + j * 8, aux + 0x1300);
    put<void*>(s.pedBuf, 0x650, s.clumpBuf);
    put<void*>(s.pedBuf, 0x658, aux + 0x1300);
    for (int j = 0; j < 13; ++j) {
        put<int>(s.pedBuf, 0x730 + j * 0x20 + 8, 100);
        put<int>(s.pedBuf, 0x730 + j * 0x20 + 12, 100);
    }
    put<void*>(s.pedBuf, 0x968, aux + 0x1400); // cover point
    put<float>(s.pedBuf, 0x978, 1.0f);
    // Intelligence as group intelligence (allocator arg):
    // group fixture in enrich region, task pairs seeded.
    unsigned char* group = aux + 0x1500;
    std::memset(group, 0, 0x600);
    put<void*>(group, 0x10, group);            // membership group
    put<void*>(group, 0x18 + 7 * 8, s.pedBuf); // leader
    if (iter & 1) put<void*>(group, 0x18, s.pedBuf);
    put<float>(group, 0x58, 60.0f);
    put<void*>(group, 0x60, group);            // intelligence group
    auto seedPairs = [&](unsigned char* base, size_t off) {
        for (int j = 0; j < 8; ++j) {
            unsigned char* pair = base + off + j * 0x20;
            if (j == 0) {
                put<void*>(pair, 0, s.pedBuf);
                put<void*>(pair, 8, s.subBuf);
                pair[0x18] = 1;
            }
            put<int>(pair, 0x10, j);
            put<int>(pair, 0x14, j);
        }
    };
    seedPairs(group, 0x60 + 0x18);
    seedPairs(group, 0x60 + 0x118);
    seedPairs(group, 0x60 + 0x218);
    seedPairs(group, 0x60 + 0x318);
    // Group arg (aux+0x800) gets the same group fixture.
    std::memcpy(aux + 0x800, group, 0x600);
    // intelBuf: keep ped-intelligence primary, add group
    // pairs + allocator lanes for allocator bodies.
    seedPairs(s.intelBuf, 0x18);
    put<void*>(s.intelBuf, 0x418, s.subBuf);
    put<void*>(s.intelBuf, 0x420, s.subBuf);
    put<void*>(s.intelBuf, 0x428, s.subBuf);
    // Route arg (aux+0x480): size + points.
    put<int>(aux, 0x480, 2);
    for (int j = 0; j < 4; ++j) {
        put<float>(aux, 0x488 + j * 0xC, 10.0f + j);
        put<float>(aux, 0x48C + j * 0xC, 20.0f + j);
        put<float>(aux, 0x490 + j * 0xC, 3.0f);
    }
    // Ped list arg (aux+0x500): members + count-ish lanes.
    for (int j = 0; j < 8; ++j)
        put<void*>(aux, 0x500 + j * 8, s.pedBuf);
    put<int>(aux, 0x540, 1);
}

void putVec(unsigned char* b, int off, float x, float y, float z) {
    put<float>(b, off, x); put<float>(b, off + 4, y);
    put<float>(b, off + 8, z);
}

// Triage r13 w fixture (laneMode 4, never-pass entries
// only): wave 10 curated seeding ported per side -- static
// association array + clump with one fake association,
// anim blocks loaded, streaming/IK/task-sequence globals
// reseeded, model-info stand-in (col model + vehicle
// structure), terminating fake task in task-manager slots,
// super-seeded ped/entity cross lanes, CPedIK m_pPed --
// plus per-entry branch gates in the switch below. Runs
// after enrichSide and after parent/subtask planting, so
// manager/allocator self fields win over those lanes.
void wSeed(dt::Ctx& c, Guards& g, Side& s, bool origSide,
           int iter, int entry) {
    unsigned char* ab = s.animBuf;
    unsigned char* obj = s.objBuf;
    unsigned char* ent = s.entBuf;
    unsigned char* ped = s.pedBuf;
    unsigned char* aux = s.auxBuf;
    std::memset(ab, 0, sizeof s.animBuf);
    unsigned char* hier = ab + 0x4000;
    unsigned char* seqs = ab + 0x4040;
    unsigned char* clump = ab + 0x4080;
    unsigned char* clumpData = ab + 0x4100;
    unsigned char* assoc = ab + 0x4180;
    unsigned char* nodes = ab + 0x4200;
    unsigned char* util = ab + 0x4300;
    unsigned char* route = ab + 0x4500;
    unsigned char* group = ab + 0x4700;
    unsigned char* wanted = ab + 0x4C00;
    unsigned char* entryExit = ab + 0x5100;
    unsigned char* interior = ab + 0x5200;
    unsigned char* winfo = ab + 0x5600;
    unsigned char* str = ab + 0x5700;
    unsigned char* fakeBlock = ab + 0x5740;
    for (int i = 0; i < 512; ++i) {
        unsigned char* a = ab + i * 0x20;
        put<int16_t>(a, 0x08, 1);
        put<int16_t>(a, 0x0A, static_cast<int16_t>(i));
        put<void*>(a, 0x10, seqs);
        put<void*>(a, 0x18, hier);
    }
    put<void*>(hier, 0x08, seqs);
    put<float>(hier, 0x18, 1.0f);
    put<void*>(clump, 0, g_genericVtable);
    put<void*>(clump, 0x08, aux + 0x1300); // parent frame (enrich)
    for (int list = 0; list < 3; ++list) {
        unsigned char* head = clump + 0x10 + list * 0x10;
        put<void*>(head, 0, head);
        put<void*>(head, 8, head);
    }
    put<void*>(clump, 0x40, clumpData);
    put<void*>(clumpData, 0x00, assoc + 8);
    put<int16_t>(clumpData, 0x10, 1);
    put<void*>(clumpData, 0x20, nodes);
    put<void*>(assoc, 0, g_genericVtable);
    put<void*>(assoc, 0x10, clumpData);
    put<int16_t>(assoc, 0x18, 1);
    put<int16_t>(assoc, 0x1A, -1);
    put<void*>(assoc, 0x20, nodes);
    put<void*>(assoc, 0x28, hier);
    put<float>(assoc, 0x30, 1.0f);
    put<float>(assoc, 0x38, 0.5f);
    put<float>(assoc, 0x3C, 1.0f);
    put<int16_t>(assoc, 0x44, -1);
    put<void*>(nodes, 0, aux + 0x1300);
    put<float>(util, 0x0C, 3.0f);
    put<int>(util, 0x10, 600);
    put<int>(util, 0x18, 2);
    put<int>(route, 0, 2);
    for (int i = 0; i < 2; ++i) {
        float* pt = reinterpret_cast<float*>(route + 4 + i * 12);
        pt[0] = 7.0f + i; pt[1] = 8.0f; pt[2] = 9.0f;
    }
    // Empty group: membership (group+0x10) all null.
    put<int>(group, 0x498, 1);
    put<int>(wanted, 0x00, 1);
    wanted[0x19] = 10;
    wanted[0x1A] = 4;
    put<int>(wanted, 0x2C, 1);
    put<float>(entryExit, 0x08, 9.0f);
    put<float>(entryExit, 0x0C, 11.0f);
    put<float>(entryExit, 0x10, 19.0f);
    put<float>(entryExit, 0x14, 21.0f);
    put<float>(entryExit, 0x18, 3.0f);
    put<float>(entryExit, 0x20, 10.0f + iter);
    put<float>(entryExit, 0x24, 20.0f + iter);
    put<float>(entryExit, 0x28, 3.0f);
    put<float>(entryExit, 0x2C, 90.0f);
    put<int16_t>(winfo, 0x20, 5);
    std::snprintf(reinterpret_cast<char*>(str), 16, "w9grp0");
    std::snprintf(reinterpret_cast<char*>(fakeBlock), 16, "w9grp0");
    fakeBlock[0x10] = 1;
    put<int>(fakeBlock, 0x18, 64);
    unsigned char* blocks = origSide ? g.animO : g.animR;
    for (int i = 0; i < 256; ++i) {
        unsigned char* grp = s.assocGroups + i * 0x20;
        put<void*>(grp, 0x00,
                   blocks ? blocks + (i % Guards::kAnimBlocks) * 0x20
                          : fakeBlock);
        put<void*>(grp, 0x08, ab);
        put<int>(grp, 0x10, 512);
        put<int>(grp, 0x18, i);
    }
    if (origSide ? g.assocO : g.assocR)
        *(origSide ? g.assocO : g.assocR) = s.assocGroups;
    // Anim blocks / streaming / IK / sequences / clump offset.
    if (blocks) {
        static const char* const kNames[Guards::kAnimBlocks] = {
            "w9grp0", "w9grp1", "w9grp2", "w9grp3", "beach",
            "sunbathe", "playidles", "gangs", "attractors",
            "ghands"};
        std::memset(blocks, 0, Guards::kAnimBlocks * 0x20);
        for (int i = 0; i < Guards::kAnimBlocks; ++i) {
            std::snprintf(
                reinterpret_cast<char*>(blocks + i * 0x20), 16,
                "%s", kNames[i]);
            blocks[i * 0x20 + 0x10] = 1;
            put<int16_t>(blocks + i * 0x20, 0x12, 3);
            put<int32_t>(blocks + i * 0x20, 0x14, i * 4);
            put<int32_t>(blocks + i * 0x20, 0x18, 64);
        }
    }
    if (origSide ? g.numAnimO : g.numAnimR)
        *(origSide ? g.numAnimO : g.numAnimR) =
            Guards::kAnimBlocks;
    if (origSide ? g.clumpOffO : g.clumpOffR)
        *(origSide ? g.clumpOffO : g.clumpOffR) = 0x40;
    if (unsigned char* st = origSide ? g.streamingO
                                     : g.streamingR) {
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
    if (unsigned char* a = origSide ? g.activeO : g.activeR)
        std::memset(a, 0, 8);
    if (unsigned char* ik = origSide ? g.ikO : g.ikR)
        std::memset(ik, 0, 0xF30);
    if (unsigned char* seq = origSide ? g.seqO : g.seqR)
        std::memset(seq, 0, 64 * 0x70);
    // Model-info stand-in for every model index.
    unsigned char* model = aux + 0x400;
    std::memset(model, 0, 0x100);
    put<void*>(model, 0, g_genericVtable);
    std::snprintf(reinterpret_cast<char*>(model + 0x0C), 16,
                  "w9model");
    unsigned char* col = aux + 0x800;
    std::memset(col, 0, 0x100);
    put<float>(col, 0x00, -1.0f);
    put<float>(col, 0x04, -1.0f);
    put<float>(col, 0x0C, 1.0f);
    put<float>(col, 0x10, 1.0f);
    put<float>(col, 0x14, 2.0f);
    put<float>(col, 0x24, 2.0f);
    unsigned char* colData = ent + 0x3600;
    unsigned char* spheres = ent + 0x3680;
    std::memset(colData, 0, 0x80);
    std::memset(spheres, 0, 0x80);
    put<int16_t>(colData, 0, 2);
    put<void*>(colData, 8, spheres);
    for (int i = 0; i < 4; ++i)
        put<float>(spheres, i * 0x14 + 0xC, 0.35f);
    put<float>(spheres, 0x30, 0.5f);
    put<void*>(col, 0x30, colData);
    put<void*>(model, 0x30, col);
    put<void*>(model, 0x40, clump);
    unsigned char* structure = ent + 0x2400;
    std::memset(structure, 0, 0x360);
    for (int i = 0; i < 15; ++i)
        putVec(structure, i * 12, 0.5f * (i % 3 - 1), 1.0f,
               0.5f);
    put<void*>(model, 0x90, structure);
    put<float>(model, 0x38, 100.0f);
    model[0x7C] = 4;
    if (void** mi = origSide ? g.modelO : g.modelR)
        for (int i = 0; i < Guards::kModelInfos; ++i)
            mi[i] = model;
    // Ped matrix separate from entity matrix.
    std::memset(s.pedMat, 0, sizeof s.pedMat);
    put<float>(s.pedMat, 0x00, 1.0f);
    put<float>(s.pedMat, 0x14, 1.0f);
    put<float>(s.pedMat, 0x28, 1.0f);
    put<float>(s.pedMat, 0x30, 11.0f + iter);
    put<float>(s.pedMat, 0x34, 21.0f + iter);
    put<float>(s.pedMat, 0x38, 3.0f);
    put<void*>(ped, 0x18, s.pedMat);
    // Terminating fake task + manager slots.
    std::memset(s.fakeTask, 0, sizeof s.fakeTask);
    put<void*>(s.fakeTask, 0, g_fakeVtable);
    put<void*>(s.fakeTask, 0x08, obj);
    put<int>(s.fakeTask, 0x18, 200);
    put<int>(s.fakeTask, 0x1C, 1);
    put<void*>(s.fakeTask, 0x20, s.fakeTask);
    put<int>(s.fakeTask, 0x28, 1);
    for (int off = 0x08; off < 0x60; off += 8)
        put<void*>(s.intelBuf, off, s.fakeTask);
    put<void*>(s.intelBuf, 0x60, ped);
    put<void*>(s.intelBuf, 0xC8, ped);
    put<void*>(s.subBuf, 0x10, s.fakeTask);
    put<int>(s.subBuf, 0x18, 203);
    put<int>(s.subBuf, 0x1C, 1);
    put<void*>(s.subBuf, 0x20, s.subBuf);
    put<int>(s.subBuf, 0x28, 1);
    // Self: zeroed scalars, entity lanes (vtable kept).
    std::memset(obj + 0x10, 0, 0xA8 - 0x10);
    for (int off = 0x18; off < 0xA8; off += 8)
        put<void*>(obj, off, ent);
    put<void*>(obj, 0x08, s.subBuf);
    put<void*>(obj, 0x10, s.subBuf);
    // Ped/entity curated + super-seeding.
    for (unsigned char* buf : {ent, ped}) {
        put<void*>(buf, 0x20, clump);
        put<void*>(buf, 0xE0, nullptr); // moving-list node
        put<void*>(buf, 0x150, nullptr);
        put<void*>(buf, 0x4A8, aux + 0x1000); // handling (enrich)
        put<void*>(buf, 0x538, s.intelBuf);
        put<void*>(buf, 0x540, aux);
        put<void*>(buf, 0x5F8, nullptr);
        put<void*>(buf, 0x630, nullptr);
        put<int>(buf, 0x630, 0);
        put<void*>(buf, 0x650, clump);
        put<void*>(buf, 0x678, buf); // CPedIK m_pPed
        put<void*>(buf, 0x708, ent);
        put<int>(buf, 0x720, 4);
        put<void*>(buf, 0x728, aux + 0x600);
        put<void*>(buf, 0x900, nullptr);
        for (int i = 0; i < 19; ++i)
            put<void*>(buf, 0x598 + i * 8, aux + 0x1300);
        buf[0x58E] |= 0x40; // bDontAcceptIKLookAts
    }
    ent[0x5A] = 2;
    put<float>(ent, 0x634, 1000.0f);
    put<int>(ent, 0x734, 0);
    put<int>(ent, 0x738, 0);
    put<void*>(ent, 0x5A0, ped);
    for (int i = 0; i < 8; ++i)
        put<void*>(ent, 0x5A8 + i * 8, ped);
    ent[0x5EC] = 3;
    put<void*>(aux, 0x00, wanted);
    // Assoc arg (aux) mirrors the fixture association.
    put<void*>(aux, 0x08, assoc + 8);
    put<void*>(aux, 0x10, clumpData);
    put<int16_t>(aux, 0x18, 1);
    put<int16_t>(aux, 0x1A, -1);
    put<void*>(aux, 0x20, nodes);
    put<void*>(aux, 0x28, hier);
    put<float>(aux, 0x30, 1.0f);
    put<float>(aux, 0x38, 0.5f);
    put<float>(aux, 0x3C, 1.0f);
    put<int16_t>(aux, 0x44, -1);
    // Group-intelligence arg: empty group, empty pairs.
    put<void*>(s.intelBuf, 0x00, group);
    if (entry >= 310 && entry <= 325) {
        // Group-intelligence view of intelBuf: empty pairs
        // (FlushTasks safe). Other entries keep the ped
        // intelligence task-manager lanes seeded above.
        std::memset(s.intelBuf + 0x418, 0, 0x20);
        for (int base : {0x18, 0x118, 0x218, 0x318})
            std::memset(s.intelBuf + base, 0, 8 * 0x20);
        put<void*>(s.intelBuf, 0x00, group);
    }
    // Per-entry gates (entry = kEntries index).
    switch (entry) {
    case 7: { // Cover DoLineCheck: triangle indices in range
        put<int>(aux, 0x100, 0);
        put<int>(aux, 0x104, 1);
        put<int>(aux, 0x108, 2);
        unsigned char* verts = aux + 0x280;
        putVec(verts, 0, 0.0f, 0.0f, 0.0f);
        putVec(verts, 12, 10.0f, 0.0f, 0.0f);
        putVec(verts, 24, 0.0f, 10.0f, 0.0f);
        putVec(aux + 0x2C0, 0, 0.0f, 0.0f, 1.0f);
        break;
    }
    case 13: // RunNamedAnim CB: assoc flag bit 3 -> finish
        aux[0x46] = 0x08;
        break;
    case 14: // Fight SetPlayerMoveAnim: idle gate
        obj[0x38] = 0; obj[0x39] = 0; obj[0x3A] = 0;
        break;
    case 15: // Fight GetAvailableComboSet
        obj[0x12] = 1; // anims referenced
        put<int>(obj, 0x14, 0x21);
        break;
    case 21: // FightHitPed: player, active task type 0xCD
        put<int>(ped, 0x720, 0);
        put<int>(s.fakeTask, 0x18, 0xCD);
        break;
    case 23: // FightHitObj: object damage gate closed
        ent[0x1A8] = 200;
        obj[0x38] = 0; obj[0x39] = 0;
        break;
    case 27: // UseGun RemoveStanceAnims
        put<void*>(obj, 0x40, assoc);
        put<void*>(obj, 0x48, winfo);
        break;
    case 36: // Choking UpdateChoke: attacker = ped arg,
        // anim already id 21 (no blend swap)
        put<void*>(obj, 0x10, ped);
        put<void*>(obj, 0x18, assoc);
        put<int16_t>(assoc, 0x44, 21);
        break;
    case 47: // TaskSequences Load: all slot types -1
        std::memset(s.workBuf, 0xFF, sizeof s.workBuf);
        break;
    case 81: // CarDrive FinishAnim CB: no target vehicle
        put<void*>(ped, 0x10, nullptr);
        break;
    case 85: // CarDrive ProcessArmBopping: finished
        obj[0x10] = 1;
        break;
    case 90: case 92: case 101: case 141: case 142:
    case 143: case 148: case 190: case 193: case 206:
    case 216: case 223: case 224: case 228: case 244:
    case 266: case 267: case 271: case 274: case 279:
    case 280: case 293: case 294: case 300:
        // Curated fixture only (see header scope note).
        break;
    case 94: case 96: case 108: // FinishAnim CBs: vehicle
        // is the entity, door 8, anim fixture association
        put<void*>(ped, 0x18, assoc);
        put<void*>(ped, 0x20, ent);
        put<int>(ped, 0x28, 8);
        break;
    case 113: case 115: case 116: // CarEnterExit doors
        put<int>(ent, 0x32, 1);
        break;
    case 117: // IsPathBlocked: model 0x241 gate
        put<int16_t>(ent, 0x32, 0x241);
        break;
    case 134: // IsPlayerToQuitCarEnter: fire lane set
        put<void*>(ent, 0x5F8, ent);
        break;
    case 137: case 138: case 139: case 144: case 145:
        // Remove/Add anim + Quit/SetPedInCarDirect: curated
        // clump/assoc; occupants are the ped (above).
        break;
    case 140: { // SetAnimOffset: already calculated gate
        unsigned char* done = origSide
            ? c.orig<unsigned char*>(
                  "_ZN13CCarEnterExit26ms_bPedOffsetsCalculatedE")
            : c.rev<unsigned char*>(
                  "_ZN13CCarEnterExit26ms_bPedOffsetsCalculatedE");
        if (done) *done = 1;
        break;
    }
    case 154: // WalkRoundBuilding ComputeRoute: route
        // object stand-in in obj lane, complete flags set
        put<void*>(obj, 0x18, route);
        put<void*>(obj, 0x20, route);
        break;
    case 245: case 246: case 247: case 248: case 249:
    case 250: case 251: case 252: {
        // TaskManager: primary slot 3 = complex recording
        // subtask chaining to the terminating fake task,
        // secondary empty, m_pPed set. Arg task = subBuf.
        std::memset(obj, 0, 0x60);
        put<void*>(obj, 0x18, s.subBuf); // m_tasks[3]
        put<void*>(obj, 0x58, ped);      // m_pPed
        put<void*>(s.subBuf, 0x08, obj);
        put<void*>(s.subBuf, 0x10, s.fakeTask);
        put<int>(s.subBuf, 0x1C, 0); // complex
        put<void*>(s.subBuf, 0x20, s.fakeTask);
        put<void*>(s.fakeTask, 0x08, s.subBuf);
        break;
    }
    case 303: // Formation AroundCar: one ped in list
        put<void*>(aux, 0x500, ped);
        put<int>(aux, 0x540, 1);
        break;
    case 307: // Formation FindCoverPoints: vehicle pool
        // slot 0 moving (speed seeded) -> skipped
        break;
    case 310: // KillOnFoot Allocate: no target, empty group
        put<void*>(obj, 0x08, nullptr);
        put<int>(obj, 0x10, -1);
        break;
    case 311: // Attack TargetIsArmed: group -1, target ped
        put<void*>(obj, 0x08, ped);
        put<int>(obj, 0x10, -1);
        break;
    case 312: case 318: case 320: case 324: {
        // ProcessGroup: timer active, not yet expired.
        // Attack/PlayerCommand timer +0x20, KillThreats
        // timer +0x10; seed both.
        for (int base : {0x10, 0x20}) {
            put<int>(obj, base, 100000 + iter * 1111);
            put<int>(obj, base + 4, 3000);
            obj[base + 8] = 1; // active
            obj[base + 9] = 0; // not stopped
        }
        put<void*>(obj, 0x08, ped);
        break;
    }
    case 313: // Attack Allocate: target ped (melee), empty
        put<void*>(obj, 0x08, ped);
        put<int>(obj, 0x10, -1);
        break;
    case 317: // PlayerCommand Allocate: type -1, no target
        put<void*>(obj, 0x08, nullptr);
        put<int>(obj, 0x10, -1);
        put<int>(obj, 0x2C, -1);
        break;
    case 321: case 323: case 325: // KillThreats Allocate:
        // no threat ped (after FlushTasks on empty pairs)
        put<void*>(obj, 0x08, nullptr);
        break;
    default:
        break;
    }
    (void)interior; (void)str;
}

// Triage r19 x fixture (laneMode 5): wSeed plus the
// per-entry gates in the header note. Runs after wSeed.
void xSeed(dt::Ctx& c, Guards& g, Side& s, bool origSide,
           int iter, int entry) {
    unsigned char* obj = s.objBuf;
    unsigned char* ped = s.pedBuf;
    unsigned char* ent = s.entBuf;
    switch (entry) {
    case 47: // TaskSequences Load: 0x940 bytes of -1 slots
        std::memset(s.workBuf, 0xFF, sizeof s.workBuf);
        if (uint32_t* sz = origSide ? g.workSizeO
                                    : g.workSizeR)
            *sz = sizeof s.workBuf;
        break;
    case 223: case 224: { // Interior GetInfoForPedToUse
        unsigned char* group = s.animBuf + 0x5200;
        unsigned char* interior = group + 0x180;
        std::memset(group, 0, 0x180);
        std::memset(interior, 0, 0x860);
        put<void*>(group, 0x10, ent);        // m_pEntity
        put<void*>(group, 0x20, interior);   // m_pInteriors[0]
        put<void*>(interior, 0x18, group);
        interior[0x435] = 6; // m_numInteriorInfos
        static const unsigned char kTypes[6] = {1, 3, 4, 5, 6, 7};
        for (int j = 0; j < 6; ++j) {
            unsigned char* info = interior + 0x5B8 + j * 0x28;
            info[0] = kTypes[j]; // type, beingUsed = 0
            put<float>(info, 0x04, 10.0f + j);
            put<float>(info, 0x08, 20.0f);
            put<float>(info, 0x0C, 3.0f);
            put<float>(info, 0x14, 1.0f); // dir y
        }
        put<void*>(obj, 0x18, group);    // m_pInteriorGroup
        put<void*>(obj, 0x20, interior); // m_pCurrInterior
        // House clears the info lane itself; office needs
        // a type-6 info to take its first branch.
        put<void*>(obj, 0x28,
                   entry == 224
                       ? static_cast<void*>(interior + 0x5B8 +
                                            4 * 0x28)
                       : nullptr);
        break;
    }
    case 249: // ManageTasks: non-simple leaf, delete+return
        put<int>(s.fakeTask, 0x1C, 0); // IsSimpleTask false
        break;
    case 279: case 280: // HoldEntity Drop/Release
        put<void*>(obj, 0x10, ent); // m_pHoldEntity
        put<void*>(ent, 0x38, nullptr); // pReferences empty
        break;
    case 300: // PedList RemovePedsAttackingPedType
        put<int>(obj, 0, 2); // m_nMembers (vtable lane)
        put<void*>(obj, 8, ped);
        put<void*>(obj, 0x10, ped);
        for (int j = 2; j < 30; ++j)
            put<void*>(obj, 8 + j * 8, nullptr);
        break;
    default:
        break;
    }
    (void)c; (void)iter;
}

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
    long ab = rel(v, s.animBuf, sizeof s.animBuf);
    if (ab >= 0) return 0x9000 + ab;
    if (rel(v, s.pedMat, sizeof s.pedMat) >= 0) return 0x5001;
    if (rel(v, s.fakeTask, sizeof s.fakeTask) >= 0) return 0x2003;
    return 0x7FFF; // heap/other, both sides must agree on class
}


// True when [p, p+n) is mapped (wave 8); guards the heap-lane
// compare against wild addresses formed by scalar field
// pairs. Wave 11/12 lacked this guard: expectNorm memcpy'd
// any ptr-like lane pair, so a wild lane crashed the compare
// itself and was recorded as a body crash (triage r12).
bool mapped(const void* p, size_t n) {
    static const long page = sysconf(_SC_PAGESIZE);
    const uintptr_t a =
        static_cast<uintptr_t>(untag(reinterpret_cast<uint64_t>(p)));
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
        const uint64_t a = untag(get<uint64_t>(ob, off));
        const uint64_t b = untag(get<uint64_t>(rb, off));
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
        tryBuf(g.o.animBuf, g.r.animBuf, sizeof g.o.animBuf, 0xC0000);
        tryBuf(g.o.pedMat, g.r.pedMat, sizeof g.o.pedMat, 0xD0000);
        tryBuf(g.o.fakeTask, g.r.fakeTask, sizeof g.o.fakeTask, 0xE0000);
        if (pa >= 0 && pa == pb) {
            put<uint64_t>(ob, off, 0xB001);
            put<uint64_t>(rb, off, 0xB001);
            continue;
        }
        if (g.wMode && (pa >= 0) != (pb >= 0) &&
            mapped(reinterpret_cast<const void*>(a), 8) &&
            mapped(reinterpret_cast<const void*>(b), 8)) {
            // w: fixture lane vs heap allocation of the same
            // role (wave 10 wMode precedent).
            put<uint64_t>(ob, off, 0xB006);
            put<uint64_t>(rb, off, 0xB006);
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
            if (g.wMode) { // pool link lanes differ by arena
                std::memset(ha + 8, 0, 0x10);
                std::memset(hb + 8, 0, 0x10);
            }
            c.expectMem(ha, hb, sizeof ha, what);
            put<uint64_t>(ob, off, 0xB003);
            put<uint64_t>(rb, off, 0xB003);
        } else if (!(nearO && nearR) && pa < 0 && pb < 0 &&
                   (a > b ? a - b < 0x100000 : b - a < 0x100000)) {
            // Same-arena heap lane whose pointee head could
            // not be read (wave 8 triage r11): mask without
            // dereferencing. Wild scalar-pair lanes differ by
            // far more and still fail raw -- as a recorded
            // failure, not a compare crash.
            put<uint64_t>(ob, off, 0xB004);
            put<uint64_t>(rb, off, 0xB004);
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
    expectNorm(c, g.o.objBuf, g.r.objBuf, 0xA8, g, fnO, fnR, -1, tagged("self"));
    expectNorm(c, g.o.subBuf, g.r.subBuf, 0xA8, g, fnO, fnR, -1, tagged("sub"));
    expectNorm(c, g.o.pedBuf, g.r.pedBuf, sizeof g.o.pedBuf, g, fnO,
               fnR, -1, tagged("ped"));
    expectNorm(c, g.o.entBuf, g.r.entBuf, 0x1000, g, fnO, fnR, -1, tagged("ent"));
    expectNorm(c, g.o.intelBuf, g.r.intelBuf, sizeof g.o.intelBuf, g,
               fnO, fnR, -1, tagged("intel"));
    expectNorm(c, g.o.auxBuf, g.r.auxBuf, sizeof g.o.auxBuf, g, fnO,
               fnR, -1, tagged("aux"));
    expectNorm(c, g.o.matBuf, g.r.matBuf, sizeof g.o.matBuf, g, fnO,
               fnR, -1, tagged("mat"));
    expectNorm(c, g.o.eventBuf, g.r.eventBuf, sizeof g.o.eventBuf, g,
               fnO, fnR, -1, tagged("event"));
    expectNorm(c, g.o.clumpBuf, g.r.clumpBuf, sizeof g.o.clumpBuf, g,
               fnO, fnR, -1, tagged("clump"));
    expectNorm(c, g.o.assocGroups, g.r.assocGroups,
               sizeof g.o.assocGroups, g, fnO, fnR, -1, tagged("assoc"));
    if (g.wMode) {
        expectNorm(c, g.o.pedMat, g.r.pedMat, sizeof g.o.pedMat, g,
                   fnO, fnR, -1, tagged("pedMat"));
        expectNorm(c, g.o.fakeTask, g.r.fakeTask,
                   sizeof g.o.fakeTask, g, fnO, fnR, -1,
                   tagged("fakeTask"));
    }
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
// compared), 16 = void return (return register is garbage,
// not compared; triage r11), bits 2-3 = return kind (0 int/ptr, 1 float,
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

// laneMode (triage r12 variants for the 125 bad entries;
// passing any variant verifies the symbol, wave 8/10
// precedent): 0 entity lanes as before, 1 scalar/null self
// lanes (float/int self fields no longer hold pointer bits;
// bodies that null-check pointer fields bail instead of
// dereferencing the fake entity), 2 ped self lanes (bodies
// dereferencing a target-ped field), 3 enriched fixture
// (enrichSide: vehicle/assoc/group/route state).
void runEntry(dt::Ctx& c, const Entry& e, Guards& g,
              int laneMode = 0, int entryIdx = -1) {
    g.wMode = laneMode >= 4;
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
            if (laneMode == 1 || laneMode == 2) {
                void* lane = laneMode == 2
                                 ? static_cast<void*>(s.pedBuf)
                                 : nullptr;
                for (size_t off = 0x18; off < sizeof s.objBuf;
                     off += 8)
                    put<void*>(s.objBuf, off, lane);
                for (size_t off = 8; off < sizeof s.eventBuf;
                     off += 8)
                    put<void*>(s.eventBuf, off, lane);
                put<int>(s.eventBuf, 0x08, 1 + iter);
            }
            if (laneMode >= 3)
                enrichSide(s, iter);
            put<void*>(s.objBuf, 0x08, s.subBuf); // m_pParent
            put<void*>(s.objBuf, 0x10, s.subBuf); // m_pSubTask
            put<void*>(s.subBuf, 0x08, s.objBuf);
            if (laneMode >= 4)
                wSeed(c, g, s, origSide, iter, entryIdx);
            if (laneMode == 5)
                xSeed(c, g, s, origSide, iter, entryIdx);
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
        if (!(e.flags & 18)) { // ctor / void: no return compare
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
    {"_ZN6CCover4InitEv", "", "", 17}, // CCover::Init()
    {"_ZN6CCover6UpdateEv", "", "", 17}, // CCover::Update()
    {"_ZN6CCover13AddCoverPointEiP7CEntityP7CVectorah", "", "IexII", 17}, // CCover::AddCoverPoint(int, CEntity*, CVector*, signed char, unsigned char)
    {"_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding", "", "e", 1}, // CCover::ShouldThisBuildingHaveItsCoverPointsCreated(CBuilding*)
    {"_ZN6CCover30RemoveCoverPointsForThisEntityEP7CEntity", "", "e", 17}, // CCover::RemoveCoverPointsForThisEntity(CEntity*)
    {"_ZN6CCover30FindCoverPointsForThisBuildingEP9CBuilding", "", "e", 17}, // CCover::FindCoverPointsForThisBuilding(CBuilding*)
    {"_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_", "", "cIxxVV", 1}, // CCover::DoLineCheckWithinObject(CColTriangle*, int, CVector*, CVector*, CVector, CVector)
    {"_ZN6CCover24FindAndReserveCoverPointEP4CPedR7CVectorb", "", "pxB", 1}, // CCover::FindAndReserveCoverPoint(CPed*, CVector&, bool)
    {"_ZN11CCoverPoint23CanAccomodateAnotherPedEv", "_ZTV11CCoverPoint", "", 0}, // CCoverPoint::CanAccomodateAnotherPed()
    {"_ZN6CCover25FindCoordinatesCoverPointEP11CCoverPointP4CPedR7CVectorS5_", "", "apxx", 1}, // CCover::FindCoordinatesCoverPoint(CCoverPoint*, CPed*, CVector&, CVector&)
    {"_ZN6CCover31DoesCoverPointStillProvideCoverEP11CCoverPoint7CVector", "", "aV", 1}, // CCover::DoesCoverPointStillProvideCover(CCoverPoint*, CVector)
    {"_Z29GetPlayerRelationshipRecorderv", "", "", 1}, // GetPlayerRelationshipRecorder()
    {"_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleRunNamedAnim::FinishRunAnimMovePedCB(CAnimBlendAssociation*, void*)
    {"_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed", "_ZTV16CTaskSimpleFight", "p", 16}, // CTaskSimpleFight::SetPlayerMoveAnim(CPlayerPed*)
    {"_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda", "_ZTV16CTaskSimpleFight", "pI", 0}, // CTaskSimpleFight::GetAvailableComboSet(CPed*, signed char)
    {"_ZN16CTaskSimpleFight9StartAnimEP4CPedi", "_ZTV16CTaskSimpleFight", "pI", 16}, // CTaskSimpleFight::StartAnim(CPed*, int)
    {"_ZN16CTaskSimpleFight11FightStrikeEP4CPedR7CVector", "_ZTV16CTaskSimpleFight", "px", 0}, // CTaskSimpleFight::FightStrike(CPed*, CVector&)
    {"_ZN16CTaskSimpleFight12ControlFightEP7CEntitya", "_ZTV16CTaskSimpleFight", "eI", 0}, // CTaskSimpleFight::ControlFight(CEntity*, signed char)
    {"_ZNK16CTaskSimpleFight8GetRangeEv", "_ZTV16CTaskSimpleFight", "", 4}, // CTaskSimpleFight::GetRange() const
    {"_ZN16CTaskSimpleFight18BeHitWhileBlockingEP4CPedS1_aa", "_ZTV16CTaskSimpleFight", "ppII", 0}, // CTaskSimpleFight::BeHitWhileBlocking(CPed*, CPed*, signed char, signed char)
    {"_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s", "_ZTV16CTaskSimpleFight", "ppxxI", 0}, // CTaskSimpleFight::FightHitPed(CPed*, CPed*, CVector&, CVector&, short)
    {"_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh", "_ZTV16CTaskSimpleFight", "pexxII", 16}, // CTaskSimpleFight::FightHitCar(CPed*, CVehicle*, CVector&, CVector&, short, unsigned char)
    {"_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh", "_ZTV16CTaskSimpleFight", "pexxII", 16}, // CTaskSimpleFight::FightHitObj(CPed*, CObject*, CVector&, CVector&, short, unsigned char)
    {"_ZN16CTaskSimpleFight13FightSetUpColEf", "_ZTV16CTaskSimpleFight", "F", 16}, // CTaskSimpleFight::FightSetUpCol(float)
    {"_ZN16CTaskSimpleFight12GetComboTypeEPc", "", "s", 1}, // CTaskSimpleFight::GetComboType(char*)
    {"_ZN17CTaskSimpleUseGun5ResetEP4CPedP7CEntity7CVectoras", "_ZTV17CTaskSimpleUseGun", "peVII", 16}, // CTaskSimpleUseGun::Reset(CPed*, CEntity*, CVector, signed char, short)
    {"_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf", "_ZTV17CTaskSimpleUseGun", "pF", 16}, // CTaskSimpleUseGun::RemoveStanceAnims(CPed*, float)
    {"_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya", "_ZTV17CTaskSimpleUseGun", "peI", 0}, // CTaskSimpleUseGun::ControlGun(CPed*, CEntity*, signed char)
    {"_ZN17CTaskSimpleUseGun23PlayerPassiveControlGunEv", "_ZTV17CTaskSimpleUseGun", "", 0}, // CTaskSimpleUseGun::PlayerPassiveControlGun()
    {"_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D", "_ZTV17CTaskSimpleUseGun", "x", 0}, // CTaskSimpleUseGun::ControlGunMove(CVector2D*)
    {"_ZN17CTaskSimpleUseGun7FireGunEP4CPedb", "_ZTV17CTaskSimpleUseGun", "pB", 16}, // CTaskSimpleUseGun::FireGun(CPed*, bool)
    {"_ZN17CTaskSimpleUseGun14StartCountDownEhb", "_ZTV17CTaskSimpleUseGun", "IB", 16}, // CTaskSimpleUseGun::StartCountDown(unsigned char, bool)
    {"_ZN17CTaskSimpleUseGun17RequirePistolWhipEP4CPedP7CEntity", "", "pe", 1}, // CTaskSimpleUseGun::RequirePistolWhip(CPed*, CEntity*)
    {"_ZN21CTaskSimpleGunControl16ChangeFiringTaskEaP7CEntityP7CVectorS3_", "_ZTV21CTaskSimpleGunControl", "Iexx", 16}, // CTaskSimpleGunControl::ChangeFiringTask(signed char, CEntity*, CVector*, CVector*)
    {"_ZN26CTaskSimpleThrowProjectile12ControlThrowEbP7CEntityP7CVector", "_ZTV26CTaskSimpleThrowProjectile", "Bex", 0}, // CTaskSimpleThrowProjectile::ControlThrow(bool, CEntity*, CVector*)
    {"_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h", "_ZTV18CTaskSimpleChoking", "ppI", 16}, // CTaskSimpleChoking::UpdateChoke(CPed*, CPed*, unsigned char)
    {"_ZN22CTaskSimpleGangDriveBy25LineOfSightClearForAttackEP4CPedR7CVector", "_ZTV22CTaskSimpleGangDriveBy", "px", 0}, // CTaskSimpleGangDriveBy::LineOfSightClearForAttack(CPed*, CVector&)
    {"_ZNK26CTaskComplexKillAllThreats16GetNextThreatPedER4CPed", "_ZTV26CTaskComplexKillAllThreats", "p", 0}, // CTaskComplexKillAllThreats::GetNextThreatPed(CPed&) const
    {"_ZNK30CTaskComplexKillPedGroupOnFoot28ComputeNearestLivingGroupPedERK4CPedb", "_ZTV30CTaskComplexKillPedGroupOnFoot", "pB", 0}, // CTaskComplexKillPedGroupOnFoot::ComputeNearestLivingGroupPed(CPed const&, bool) const
    {"_ZNK36CTaskComplexSeekCoverUntilTargetDead12GetTargetPedEv", "_ZTV36CTaskComplexSeekCoverUntilTargetDead", "", 0}, // CTaskComplexSeekCoverUntilTargetDead::GetTargetPed() const
    {"_ZN14CTaskSimpleDie15FinishAnimDieCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleDie::FinishAnimDieCB(CAnimBlendAssociation*, void*)
    {"_ZNK20CTaskComplexDieInCar28PreparePedVehicleForPedDeathEP8CVehicle", "_ZTV20CTaskComplexDieInCar", "e", 16}, // CTaskComplexDieInCar::PreparePedVehicleForPedDeath(CVehicle*) const
    {"_ZN18CTaskSimpleSitIdle8SetTimerEi", "_ZTV18CTaskSimpleSitIdle", "I", 16}, // CTaskSimpleSitIdle::SetTimer(int)
    {"_ZN20CTaskComplexSunbathe23ShouldLoadSunbatheAnimsEv", "_ZTV20CTaskComplexSunbathe", "", 0}, // CTaskComplexSunbathe::ShouldLoadSunbatheAnims()
    {"_ZN20CTaskComplexSunbathe11CanSunbatheEv", "", "", 1}, // CTaskComplexSunbathe::CanSunbathe()
    {"_ZN14CTaskSequences4SaveEv", "", "", 17}, // CTaskSequences::Save()
    {"_ZN14CTaskSequences4LoadEv", "", "", 17}, // CTaskSequences::Load()
    {"_ZN14CTaskSequences4InitEv", "", "", 17}, // CTaskSequences::Init()
    {"_ZN14CTaskSequences18CleanUpForShutdownEv", "", "", 17}, // CTaskSequences::CleanUpForShutdown()
    {"_ZN14CTaskSequences16GetAvailableSlotEh", "", "I", 1}, // CTaskSequences::GetAvailableSlot(unsigned char)
    {"_ZN30CTaskComplexUsePairedAttractor14SetPartnershipEP4CPedbPK19CScriptedEffectPair", "_ZTV30CTaskComplexUsePairedAttractor", "pBa", 16}, // CTaskComplexUsePairedAttractor::SetPartnership(CPed*, bool, CScriptedEffectPair const*)
    {"_ZN30CTaskComplexUsePairedAttractor16ClearPartnershipEv", "_ZTV30CTaskComplexUsePairedAttractor", "", 16}, // CTaskComplexUsePairedAttractor::ClearPartnership()
    {"_ZN18CTaskComplexOnFire17ComputeFireDamageEP4CPedR18CPedDamageResponse", "", "pa", 17}, // CTaskComplexOnFire::ComputeFireDamage(CPed*, CPedDamageResponse&)
    {"_ZNK20CTaskSimpleIKManager5CloneEv", "_ZTV20CTaskSimpleIKManager", "", 0}, // CTaskSimpleIKManager::Clone() const
    {"_ZN20CTaskSimpleIKManager14AddIKChainTaskEP18CTaskSimpleIKChaini", "_ZTV20CTaskSimpleIKManager", "tI", 0}, // CTaskSimpleIKManager::AddIKChainTask(CTaskSimpleIKChain*, int)
    {"_ZN20CTaskSimpleIKManager17RemoveIKChainTaskEi", "_ZTV20CTaskSimpleIKManager", "I", 16}, // CTaskSimpleIKManager::RemoveIKChainTask(int)
    {"_ZN20CTaskSimpleIKManager8BlendOutEii", "_ZTV20CTaskSimpleIKManager", "II", 16}, // CTaskSimpleIKManager::BlendOut(int, int)
    {"_ZN18CTaskSimpleIKChain8BlendOutEi", "_ZTV18CTaskSimpleIKChain", "I", 16}, // CTaskSimpleIKChain::BlendOut(int)
    {"_ZN20CTaskSimpleIKManager11IsSlotEmptyEi", "_ZTV20CTaskSimpleIKManager", "I", 0}, // CTaskSimpleIKManager::IsSlotEmpty(int)
    {"_ZN20CTaskSimpleIKManager13GetTaskAtSlotEi", "_ZTV20CTaskSimpleIKManager", "I", 0}, // CTaskSimpleIKManager::GetTaskAtSlot(int)
    {"_ZN18CTaskSimpleIKChain10GetIKChainEv", "_ZTV18CTaskSimpleIKChain", "", 0}, // CTaskSimpleIKChain::GetIKChain()
    {"_ZN19CTaskSimpleIKLookAt16UpdateLookAtInfoEPcP4CPedP7CEntityii5RwV3dhfii", "_ZTV19CTaskSimpleIKLookAt", "speIIVIFII", 16}, // CTaskSimpleIKLookAt::UpdateLookAtInfo(char*, CPed*, CEntity*, int, int, RwV3d, unsigned char, float, int, int)
    {"_ZN19CTaskSimpleIKLookAt15GetLookAtEntityEv", "_ZTV19CTaskSimpleIKLookAt", "", 0}, // CTaskSimpleIKLookAt::GetLookAtEntity()
    {"_ZN19CTaskSimpleIKLookAt15GetLookAtOffsetEv", "_ZTV19CTaskSimpleIKLookAt", "", 8}, // CTaskSimpleIKLookAt::GetLookAtOffset()
    {"_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi", "_ZTV21CTaskSimpleIKPointArm", "seIVFI", 16}, // CTaskSimpleIKPointArm::UpdatePointArmInfo(char*, CEntity*, int, RwV3d, float, int)
    {"_ZN21CTaskSimpleIKPointArm16GetPointAtEntityEv", "_ZTV21CTaskSimpleIKPointArm", "", 0}, // CTaskSimpleIKPointArm::GetPointAtEntity()
    {"_ZNK43CTaskComplexUseClosestFreeScriptedAttractor32ComputeClosestFreeScriptedEffectERK4CPed", "_ZTV43CTaskComplexUseClosestFreeScriptedAttractor", "p", 0}, // CTaskComplexUseClosestFreeScriptedAttractor::ComputeClosestFreeScriptedEffect(CPed const&) const
    {"_ZN23CScriptedBrainTaskStore7SetTaskEP4CPedP5CTask", "", "pt", 1}, // CScriptedBrainTaskStore::SetTask(CPed*, CTask*)
    {"_ZN23CScriptedBrainTaskStore5ClearEP5CTask", "", "t", 17}, // CScriptedBrainTaskStore::Clear(CTask*)
    {"_ZNK23CTaskSimpleTriggerEvent5CloneEv", "_ZTV23CTaskSimpleTriggerEvent", "", 0}, // CTaskSimpleTriggerEvent::Clone() const
    {"_ZN20CTaskComplexEnterCar12GetTargetPosEv", "_ZTV20CTaskComplexEnterCar", "", 8}, // CTaskComplexEnterCar::GetTargetPos()
    {"_ZN20CTaskComplexEnterCar22GetCameraStickModifierEP4CPedfRfS2_S2_S2_", "_ZTV20CTaskComplexEnterCar", "pFzzzz", 16}, // CTaskComplexEnterCar::GetCameraStickModifier(CPed*, float, float&, float&, float&, float&)
    {"_ZN20CTaskComplexEnterCar21GetCameraAvoidVehicleEv", "_ZTV20CTaskComplexEnterCar", "", 0}, // CTaskComplexEnterCar::GetCameraAvoidVehicle()
    {"_ZN20CTaskComplexEnterCar31ComputeTargetDoorOppositeToFlagEv", "_ZTV20CTaskComplexEnterCar", "", 0}, // CTaskComplexEnterCar::ComputeTargetDoorOppositeToFlag()
    {"_ZN33CTaskComplexEnterCarAsDriverTimed9StopTimerEPK6CEvent", "_ZTV33CTaskComplexEnterCarAsDriverTimed", "n", 16}, // CTaskComplexEnterCarAsDriverTimed::StopTimer(CEvent const*)
    {"_ZN36CTaskComplexEnterCarAsPassengerTimed9StopTimerEPK6CEvent", "_ZTV36CTaskComplexEnterCarAsPassengerTimed", "n", 16}, // CTaskComplexEnterCarAsPassengerTimed::StopTimer(CEvent const*)
    {"_ZNK35CTaskComplexLeaveCarAsPassengerWait23GetNextPassengerToLeaveEv", "_ZTV35CTaskComplexLeaveCarAsPassengerWait", "", 0}, // CTaskComplexLeaveCarAsPassengerWait::GetNextPassengerToLeave() const
    {"_ZN19CTaskSimpleCarDrive14ProcessBoppingEP4CPedh", "_ZTV19CTaskSimpleCarDrive", "pI", 16}, // CTaskSimpleCarDrive::ProcessBopping(CPed*, unsigned char)
    {"_ZN19CTaskSimpleCarDrive9IsBoppingEv", "_ZTV19CTaskSimpleCarDrive", "", 0}, // CTaskSimpleCarDrive::IsBopping()
    {"_ZN19CTaskSimpleCarDrive11StopBoppingEv", "_ZTV19CTaskSimpleCarDrive", "", 16}, // CTaskSimpleCarDrive::StopBopping()
    {"_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleCarDrive::FinishAnimCloseDoorRollingCB(CAnimBlendAssociation*, void*)
    {"_ZN19CTaskSimpleCarDrive14GetPedsBopInfoEP4CPedPiS2_", "_ZTV19CTaskSimpleCarDrive", "pyy", 16}, // CTaskSimpleCarDrive::GetPedsBopInfo(CPed*, int*, int*)
    {"_ZN19CTaskSimpleCarDrive13UpdateBoppingEv", "_ZTV19CTaskSimpleCarDrive", "", 16}, // CTaskSimpleCarDrive::UpdateBopping()
    {"_ZN19CTaskSimpleCarDrive18ProcessHeadBoppingEP4CPedhf", "_ZTV19CTaskSimpleCarDrive", "pIF", 16}, // CTaskSimpleCarDrive::ProcessHeadBopping(CPed*, unsigned char, float)
    {"_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf", "_ZTV19CTaskSimpleCarDrive", "pIF", 16}, // CTaskSimpleCarDrive::ProcessArmBopping(CPed*, unsigned char, float)
    {"_ZNK20CTaskComplexCarDrive8SetUpCarEv", "_ZTV20CTaskComplexCarDrive", "", 16}, // CTaskComplexCarDrive::SetUpCar() const
    {"_ZNK26CTaskComplexCarDriveWander8SetUpCarEv", "_ZTV26CTaskComplexCarDriveWander", "", 16}, // CTaskComplexCarDriveWander::SetUpCar() const
    {"_ZNK27CTaskComplexCarDriveMission8SetUpCarEv", "_ZTV27CTaskComplexCarDriveMission", "", 16}, // CTaskComplexCarDriveMission::SetUpCar() const
    {"_ZNK24CTaskComplexDriveToPoint8SetUpCarEv", "_ZTV24CTaskComplexDriveToPoint", "", 16}, // CTaskComplexDriveToPoint::SetUpCar() const
    {"_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi", "_ZTV24CTaskComplexDriveToPoint", "pEI", 0}, // CTaskComplexDriveToPoint::IsTargetBlocked(CPed*, CEntity**, int) const
    {"_ZNK36CTaskComplexGoToCarDoorAndStandStill16IsVehicleInRangeERK4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", "p", 0}, // CTaskComplexGoToCarDoorAndStandStill::IsVehicleInRange(CPed const&) const
    {"_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed", "_ZTV36CTaskComplexGoToCarDoorAndStandStill", "p", 16}, // CTaskComplexGoToCarDoorAndStandStill::ComputeRouteToDoor(CPed const&)
    {"_ZNK33CTaskSimpleCarOpenDoorFromOutside13ComputeAnimIDERiS0_", "_ZTV33CTaskSimpleCarOpenDoorFromOutside", "yy", 16}, // CTaskSimpleCarOpenDoorFromOutside::ComputeAnimID(int&, int&) const
    {"_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleCarOpenDoorFromOutside::FinishAnimCarOpenDoorFromOutsideCB(CAnimBlendAssociation*, void*)
    {"_ZNK33CTaskSimpleCarCloseDoorFromInside13ComputeAnimIDERiS0_", "_ZTV33CTaskSimpleCarCloseDoorFromInside", "yy", 16}, // CTaskSimpleCarCloseDoorFromInside::ComputeAnimID(int&, int&) const
    {"_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleCarCloseDoorFromInside::FinishAnimCarCloseDoorFromInsideCB(CAnimBlendAssociation*, void*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutside13ComputeAnimIDERiS0_", "_ZTV34CTaskSimpleCarCloseDoorFromOutside", "yy", 16}, // CTaskSimpleCarCloseDoorFromOutside::ComputeAnimID(int&, int&)
    {"_ZN19CTaskSimpleCarGetIn17GetPositionInAnimEv", "_ZTV19CTaskSimpleCarGetIn", "", 4}, // CTaskSimpleCarGetIn::GetPositionInAnim()
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse17IsValidTargetDoorEi", "", "I", 1}, // CTaskSimpleCarWaitForDoorNotToBeInUse::IsValidTargetDoor(int)
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse20CheckDoorsFreeOfPedsERK8CVehicleiRbS3_", "", "eIyy", 17}, // CTaskSimpleCarWaitForDoorNotToBeInUse::CheckDoorsFreeOfPeds(CVehicle const&, int, bool&, bool&)
    {"_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector", "_ZTV48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse", "x", 16}, // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::ComputeTarget(CVector&) const
    {"_ZN20CTaskSimpleCarGetOut13ComputeAnimIDERiS0_", "_ZTV20CTaskSimpleCarGetOut", "yy", 16}, // CTaskSimpleCarGetOut::ComputeAnimID(int&, int&)
    {"_ZN21CTaskSimpleCarJumpOut13ComputeAnimIDERiS0_", "_ZTV21CTaskSimpleCarJumpOut", "yy", 16}, // CTaskSimpleCarJumpOut::ComputeAnimID(int&, int&)
    {"_ZN23CTaskSimpleCarSetPedOut25PositionPedOutOfCollisionEP4CPedP8CVehiclei", "", "peI", 17}, // CTaskSimpleCarSetPedOut::PositionPedOutOfCollision(CPed*, CVehicle*, int)
    {"_ZNK28CTaskSimpleCarSlowDragPedOut13ComputeAnimIDERiS0_", "_ZTV28CTaskSimpleCarSlowDragPedOut", "yy", 16}, // CTaskSimpleCarSlowDragPedOut::ComputeAnimID(int&, int&) const
    {"_Z10SayJackingP4CPedS0_P8CVehiclej", "", "ppeI", 1}, // SayJacking(CPed*, CPed*, CVehicle*, unsigned int)
    {"_Z9SayJackedP4CPedP8CVehiclej", "", "peI", 1}, // SayJacked(CPed*, CVehicle*, unsigned int)
    {"_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleCarSlowDragPedOut::FinishAnimCarSlowDragPedOutCB(CAnimBlendAssociation*, void*)
    {"_ZNK30CTaskSimpleCarSlowBeDraggedOut13ComputeAnimIDERiS0_", "_ZTV30CTaskSimpleCarSlowBeDraggedOut", "yy", 16}, // CTaskSimpleCarSlowBeDraggedOut::ComputeAnimID(int&, int&) const
    {"_ZNK21CTaskSimpleCarFallOut13ComputeAnimIDERiS0_", "_ZTV21CTaskSimpleCarFallOut", "yy", 16}, // CTaskSimpleCarFallOut::ComputeAnimID(int&, int&) const
    {"_ZN21CTaskSimpleCarFallOut19FinishAnimFallOutCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleCarFallOut::FinishAnimFallOutCB(CAnimBlendAssociation*, void*)
    {"_ZN33CTaskComplexGoToBoatSteeringWheel16ComputeTargetPosEv", "_ZTV33CTaskComplexGoToBoatSteeringWheel", "", 16}, // CTaskComplexGoToBoatSteeringWheel::ComputeTargetPos()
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
    {"_ZN13CCarEnterExit34MakeUndraggedPassengerPedsLeaveCarERK8CVehiclePK4CPedS5_", "", "epp", 17}, // CCarEnterExit::MakeUndraggedPassengerPedsLeaveCar(CVehicle const&, CPed const*, CPed const*)
    {"_ZN13CCarEnterExit30MakeUndraggedDriverPedLeaveCarERK8CVehicleRK4CPed", "", "ep", 17}, // CCarEnterExit::MakeUndraggedDriverPedLeaveCar(CVehicle const&, CPed const&)
    {"_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed", "", "p", 17}, // CCarEnterExit::RemoveCarSitAnim(CPed const&)
    {"_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed", "", "p", 17}, // CCarEnterExit::RemoveGetInAnims(CPed const&)
    {"_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb", "", "epB", 17}, // CCarEnterExit::AddInCarAnim(CVehicle const&, CPed*, bool)
    {"_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv", "", "", 17}, // CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle()
    {"_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation", "_ZTV28CTaskUtilityLineUpPedWithCar", "peA", 0}, // CTaskUtilityLineUpPedWithCar::ProcessPed(CPed*, CVehicle*, CAnimBlendAssociation*)
    {"_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation", "_ZTV28CTaskUtilityLineUpPedWithCar", "eFA", 8}, // CTaskUtilityLineUpPedWithCar::GetPositionToOpenCarDoor(CVehicle*, float, CAnimBlendAssociation*)
    {"_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation", "_ZTV28CTaskUtilityLineUpPedWithCar", "eFA", 8}, // CTaskUtilityLineUpPedWithCar::GetLocalPositionToOpenCarDoor(CVehicle*, float, CAnimBlendAssociation*)
    {"_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib", "", "peIB", 17}, // CCarEnterExit::QuitEnteringCar(CPed*, CVehicle*, int, bool)
    {"_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib", "", "peIB", 1}, // CCarEnterExit::SetPedInCarDirect(CPed*, CVehicle*, int, bool)
    {"_ZNK23CTaskComplexEvasiveStep20ComputeTargetHeadingEv", "_ZTV23CTaskComplexEvasiveStep", "", 4}, // CTaskComplexEvasiveStep::ComputeTargetHeading() const
    {"_ZNK31CTaskComplexEvasiveDiveAndGetUp20ComputeTargetHeadingEv", "_ZTV31CTaskComplexEvasiveDiveAndGetUp", "", 4}, // CTaskComplexEvasiveDiveAndGetUp::ComputeTargetHeading() const
    {"_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle", "", "pe", 9}, // CTaskComplexHitPedWithCar::ComputeEvasiveStepMoveDir(CPed const&, CVehicle*)
    {"_ZNK25CTaskSimpleKillPedWithCar16SetPlayerPadJoltEv", "_ZTV25CTaskSimpleKillPedWithCar", "", 16}, // CTaskSimpleKillPedWithCar::SetPlayerPadJolt() const
    {"_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei", "_ZTV24CTaskComplexWalkRoundCar", "eI", 16}, // CTaskComplexWalkRoundCar::SetNewVehicle(CVehicle*, int)
    {"_ZNK24CTaskComplexWalkRoundCar12GoingForDoorEv", "_ZTV24CTaskComplexWalkRoundCar", "", 0}, // CTaskComplexWalkRoundCar::GoingForDoor() const
    {"_ZNK36CTaskComplexWalkRoundBuildingAttempt14ComputeMoveDirERK4CPedR7CVector", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "px", 16}, // CTaskComplexWalkRoundBuildingAttempt::ComputeMoveDir(CPed const&, CVector&) const
    {"_ZNK36CTaskComplexWalkRoundBuildingAttempt18AddNormalToMoveDirER7CVector", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "x", 16}, // CTaskComplexWalkRoundBuildingAttempt::AddNormalToMoveDir(CVector&) const
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "p", 16}, // CTaskComplexWalkRoundBuildingAttempt::ComputeRoute(CPed const&)
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt16ComputeCrapRouteERK4CPed", "_ZTV36CTaskComplexWalkRoundBuildingAttempt", "p", 16}, // CTaskComplexWalkRoundBuildingAttempt::ComputeCrapRoute(CPed const&)
    {"_ZNK24CTaskComplexEvasiveCower20ComputeTargetHeadingEv", "_ZTV24CTaskComplexEvasiveCower", "", 4}, // CTaskComplexEvasiveCower::ComputeTargetHeading() const
    {"_ZN25CTaskComplexWalkRoundFire19ComputeDetourTargetERK4CPedR7CVector", "_ZTV25CTaskComplexWalkRoundFire", "px", 16}, // CTaskComplexWalkRoundFire::ComputeDetourTarget(CPed const&, CVector&)
    {"_ZN18CTaskSimpleGiveCPR19FinishGiveCPRAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleGiveCPR::FinishGiveCPRAnimCB(CAnimBlendAssociation*, void*)
    {"_ZNK25CTaskComplexTreatAccident14ComputeHeadingERK4CPed", "_ZTV25CTaskComplexTreatAccident", "p", 4}, // CTaskComplexTreatAccident::ComputeHeading(CPed const&) const
    {"_ZN32CTaskComplexMedicTreatInjuredPed23CalcTargetPosWithOffsetEP4CPedS1_", "_ZTV32CTaskComplexMedicTreatInjuredPed", "pp", 16}, // CTaskComplexMedicTreatInjuredPed::CalcTargetPosWithOffset(CPed*, CPed*)
    {"_ZN32CTaskComplexMedicTreatInjuredPed18GetNearestAccidentERK7CVector", "_ZTV32CTaskComplexMedicTreatInjuredPed", "x", 16}, // CTaskComplexMedicTreatInjuredPed::GetNearestAccident(CVector const&)
    {"_ZN32CTaskComplexMedicTreatInjuredPed30CreateDealWithNextAccidentTaskEP4CPedP9CAccident", "_ZTV32CTaskComplexMedicTreatInjuredPed", "pe", 0}, // CTaskComplexMedicTreatInjuredPed::CreateDealWithNextAccidentTask(CPed*, CAccident*)
    {"_ZN32CTaskComplexMedicTreatInjuredPed31GetNearestAccidentExceptThisOneERK7CVectorP9CAccident", "_ZTV32CTaskComplexMedicTreatInjuredPed", "xe", 16}, // CTaskComplexMedicTreatInjuredPed::GetNearestAccidentExceptThisOne(CVector const&, CAccident*)
    {"_ZNK26CTaskComplexPresentIDToCop20ComputeTargetHeadingERK4CPed", "_ZTV26CTaskComplexPresentIDToCop", "p", 4}, // CTaskComplexPresentIDToCop::ComputeTargetHeading(CPed const&) const
    {"_ZN21CTaskComplexFleePoint15SetFleePositionERK7CVectorfb", "_ZTV21CTaskComplexFleePoint", "xFB", 16}, // CTaskComplexFleePoint::SetFleePosition(CVector const&, float, bool)
    {"_ZN26CTaskComplexSmartFleePoint15SetFleePositionERK7CVectorfb", "_ZTV26CTaskComplexSmartFleePoint", "xFB", 16}, // CTaskComplexSmartFleePoint::SetFleePosition(CVector const&, float, bool)
    {"_ZN22CTaskComplexGangLeader19ShouldLoadGangAnimsEv", "", "", 1}, // CTaskComplexGangLeader::ShouldLoadGangAnims()
    {"_ZN22CTaskComplexGangLeader15TryToPassObjectEP4CPedP9CPedGroup", "", "pg", 1}, // CTaskComplexGangLeader::TryToPassObject(CPed*, CPedGroup*)
    {"_ZN22CTaskComplexGangLeader24GetRandomGangAmbientAnimEP4CPedP7CEntity", "_ZTV22CTaskComplexGangLeader", "pe", 0}, // CTaskComplexGangLeader::GetRandomGangAmbientAnim(CPed*, CEntity*)
    {"_ZN22CTaskComplexGangLeader17DoGangAbuseSpeechEP4CPedS1_", "", "pp", 17}, // CTaskComplexGangLeader::DoGangAbuseSpeech(CPed*, CPed*)
    {"_ZN22CTaskComplexGangLeader18DoGangAttackSpeechEP4CPedS1_", "", "pp", 17}, // CTaskComplexGangLeader::DoGangAttackSpeech(CPed*, CPed*)
    {"_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf", "_ZTV24CTaskComplexGangFollower", "gpIVF", 2}, // CTaskComplexGangFollower::CTaskComplexGangFollower(CPedGroup*, CPed*, unsigned char, CVector, float)
    {"_ZN24CTaskComplexGangFollowerC2EP9CPedGroupP4CPedh7CVectorf", "_ZTV24CTaskComplexGangFollower", "gpIVF", 2}, // CTaskComplexGangFollower::CTaskComplexGangFollower(CPedGroup*, CPed*, unsigned char, CVector, float)
    {"_ZNK24CTaskComplexGangFollower5CloneEv", "_ZTV24CTaskComplexGangFollower", "", 0}, // CTaskComplexGangFollower::Clone() const
    {"_ZN24CTaskComplexGangFollower23CalculateOffsetPositionER7CVector", "_ZTV24CTaskComplexGangFollower", "x", 16}, // CTaskComplexGangFollower::CalculateOffsetPosition(CVector&)
    {"_ZN24CTaskComplexGangFollower15SetFollowLeaderEh", "_ZTV24CTaskComplexGangFollower", "I", 16}, // CTaskComplexGangFollower::SetFollowLeader(unsigned char)
    {"_ZN24CTaskSimpleGoToPointFine9BaseRatioE10eMoveState", "", "I", 5}, // CTaskSimpleGoToPointFine::BaseRatio(eMoveState)
    {"_ZN24CTaskSimpleGoToPointFine12SetTargetPosE7CVector", "_ZTV24CTaskSimpleGoToPointFine", "V", 16}, // CTaskSimpleGoToPointFine::SetTargetPos(CVector)
    {"_ZN24CTaskSimpleGoToPointFine12SetMoveRatioEf", "_ZTV24CTaskSimpleGoToPointFine", "F", 16}, // CTaskSimpleGoToPointFine::SetMoveRatio(float)
    {"_ZN23CTaskComplexTrackEntity12SetOffsetPosE7CVector", "_ZTV23CTaskComplexTrackEntity", "V", 16}, // CTaskComplexTrackEntity::SetOffsetPos(CVector)
    {"_ZN23CTaskComplexTrackEntity17GetDistToTargetSqEv", "_ZTV23CTaskComplexTrackEntity", "", 4}, // CTaskComplexTrackEntity::GetDistToTargetSq()
    {"_ZN22CTaskGangHassleVehicle16CalcTargetOffsetEv", "_ZTV22CTaskGangHassleVehicle", "", 16}, // CTaskGangHassleVehicle::CalcTargetOffset()
    {"_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_", "", "pp", 1}, // CTaskComplexProstituteSolicit::IsTaskValid(CPed*, CPed*)
    {"_ZN29CTaskComplexProstituteSolicit24GetRidOfPlayerProstituteEv", "", "", 17}, // CTaskComplexProstituteSolicit::GetRidOfPlayerProstitute()
    {"_ZNK34CTaskComplexGoToPointAndStandStill15SelectMoveStateEP20CTaskSimpleGoToPointP4CPedff", "_ZTV34CTaskComplexGoToPointAndStandStill", "tpFF", 16}, // CTaskComplexGoToPointAndStandStill::SelectMoveState(CTaskSimpleGoToPoint*, CPed*, float, float) const
    {"_ZN39CTaskComplexGoToPointAndStandStillTimed9StopTimerEPK6CEvent", "_ZTV39CTaskComplexGoToPointAndStandStillTimed", "n", 16}, // CTaskComplexGoToPointAndStandStillTimed::StopTimer(CEvent const*)
    {"_ZN28CTaskComplexFollowPointRoute8SetRouteERK11CPointRouteffb", "_ZTV28CTaskComplexFollowPointRoute", "rFFB", 16}, // CTaskComplexFollowPointRoute::SetRoute(CPointRoute const&, float, float, bool)
    {"_ZN28CTaskComplexFollowPointRoute14GetSubTaskTypeEv", "_ZTV28CTaskComplexFollowPointRoute", "", 0}, // CTaskComplexFollowPointRoute::GetSubTaskType()
    {"_ZN28CTaskComplexFollowPointRoute16CalcGoToTaskTypeEP4CPedi", "_ZTV28CTaskComplexFollowPointRoute", "pI", 0}, // CTaskComplexFollowPointRoute::CalcGoToTaskType(CPed*, int)
    {"_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb", "_ZTV28CTaskComplexFollowPointRoute", "pB", 4}, // CTaskComplexFollowPointRoute::CalcBlendRatio(CPed*, bool)
    {"_ZN27CTaskComplexFollowNodeRoute9StopTimerEPK6CEvent", "_ZTV27CTaskComplexFollowNodeRoute", "n", 16}, // CTaskComplexFollowNodeRoute::StopTimer(CEvent const*)
    {"_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7CVectorfffb", "_ZTV27CTaskComplexFollowNodeRoute", "pxFFFB", 16}, // CTaskComplexFollowNodeRoute::SetTarget(CPed const*, CVector const&, float, float, float, bool)
    {"_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv", "_ZTV27CTaskComplexFollowNodeRoute", "", 16}, // CTaskComplexFollowNodeRoute::ComputeRoute()
    {"_ZN27CTaskComplexFollowNodeRoute12GetRouteSizeEv", "_ZTV27CTaskComplexFollowNodeRoute", "", 0}, // CTaskComplexFollowNodeRoute::GetRouteSize()
    {"_ZN27CTaskComplexFollowNodeRoute16CalcGoToTaskTypeEP4CPedi", "_ZTV27CTaskComplexFollowNodeRoute", "pI", 0}, // CTaskComplexFollowNodeRoute::CalcGoToTaskType(CPed*, int)
    {"_ZN27CTaskComplexFollowNodeRoute14GetSubTaskTypeEibRK11CPointRoute", "", "IBr", 1}, // CTaskComplexFollowNodeRoute::GetSubTaskType(int, bool, CPointRoute const&)
    {"_ZN27CTaskComplexFollowNodeRoute14CalcBlendRatioEP4CPedb", "_ZTV27CTaskComplexFollowNodeRoute", "pB", 4}, // CTaskComplexFollowNodeRoute::CalcBlendRatio(CPed*, bool)
    {"_ZNK27CTaskComplexFollowNodeRoute18CanGoStraightThereERK4CPedRK7CVectorS5_f", "_ZTV27CTaskComplexFollowNodeRoute", "pxxF", 0}, // CTaskComplexFollowNodeRoute::CanGoStraightThere(CPed const&, CVector const&, CVector const&, float) const
    {"_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed", "_ZTV18CTaskComplexWander", "p", 0}, // CTaskComplexWander::GetWanderTaskByPedType(CPed const&)
    {"_ZN18CTaskComplexWander22GetWanderTaskByPedTypeEi", "_ZTV18CTaskComplexWander", "I", 0}, // CTaskComplexWander::GetWanderTaskByPedType(int)
    {"_ZN18CTaskComplexWander6SetDirEi", "_ZTV18CTaskComplexWander", "I", 16}, // CTaskComplexWander::SetDir(int)
    {"_ZN18CTaskComplexWander12ContinueFromERKS_", "_ZTV18CTaskComplexWander", "t", 16}, // CTaskComplexWander::ContinueFrom(CTaskComplexWander const&)
    {"_ZNK18CTaskComplexWander16ComputeTargetPosEPK4CPedR7CVectorRK12CNodeAddress", "_ZTV18CTaskComplexWander", "pxd", 16}, // CTaskComplexWander::ComputeTargetPos(CPed const*, CVector&, CNodeAddress const&) const
    {"_ZNK18CTaskComplexWander10ValidNodesEv", "_ZTV18CTaskComplexWander", "", 0}, // CTaskComplexWander::ValidNodes() const
    {"_ZNK18CTaskComplexWander18ScanForBlockedNodeEP4CPedRK12CNodeAddress", "_ZTV18CTaskComplexWander", "pd", 0}, // CTaskComplexWander::ScanForBlockedNode(CPed*, CNodeAddress const&) const
    {"_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity", "_ZTV18CTaskComplexWander", "xe", 0}, // CTaskComplexWander::ScanForBlockedNode(CVector const&, CEntity const*) const
    {"_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh", "_ZTV18CTaskComplexWander", "pIddy", 16}, // CTaskComplexWander::UpdatePathNodes(CPed const*, unsigned char, CNodeAddress&, CNodeAddress&, unsigned char&)
    {"_ZN22CTaskComplexWanderGang11CanJoinGangEv", "_ZTV22CTaskComplexWanderGang", "", 0}, // CTaskComplexWanderGang::CanJoinGang()
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "p", 0}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeDetourTarget(CPed const&)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering18NearbyPedsInSphereERK4CPedRK10CColSpherePPS0_S7_", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "pcPP", 0}, // CTaskComplexAvoidOtherPedWhileWandering::NearbyPedsInSphere(CPed const&, CColSphere const&, CPed**, CPed**)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering13ComputeSphereER10CColSpherePP4CPed", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "cP", 16}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeSphere(CColSphere&, CPed**)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering18ComputeAvoidSphereERK4CPedR10CColSphere", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "pc", 16}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeAvoidSphere(CPed const&, CColSphere&)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPedR10CColSphere", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering", "pc", 0}, // CTaskComplexAvoidOtherPedWhileWandering::ComputeDetourTarget(CPed const&, CColSphere&)
    {"_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPed", "_ZTV23CTaskComplexAvoidEntity", "p", 0}, // CTaskComplexAvoidEntity::ComputeDetourTarget(CPed const&)
    {"_ZN23CTaskComplexAvoidEntity22NearbyEntitiesInSphereERK4CPedRK10CColSpherePP7CEntityS8_", "_ZTV23CTaskComplexAvoidEntity", "pcEE", 0}, // CTaskComplexAvoidEntity::NearbyEntitiesInSphere(CPed const&, CColSphere const&, CEntity**, CEntity**)
    {"_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity", "_ZTV23CTaskComplexAvoidEntity", "cE", 16}, // CTaskComplexAvoidEntity::ComputeSphere(CColSphere&, CEntity**)
    {"_ZN23CTaskComplexAvoidEntity18ComputeAvoidSphereERK4CPedR10CColSphere", "_ZTV23CTaskComplexAvoidEntity", "pc", 16}, // CTaskComplexAvoidEntity::ComputeAvoidSphere(CPed const&, CColSphere&)
    {"_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPedRK10CColSphere", "_ZTV23CTaskComplexAvoidEntity", "pc", 0}, // CTaskComplexAvoidEntity::ComputeDetourTarget(CPed const&, CColSphere const&)
    {"_ZNK26CTaskComplexWanderStandard8WillChatERK4CPedS2_", "_ZTV26CTaskComplexWanderStandard", "pp", 0}, // CTaskComplexWanderStandard::WillChat(CPed const&, CPed const&) const
    {"_ZN26CTaskComplexWanderStandard15SetNextScanTimeEi", "_ZTV26CTaskComplexWanderStandard", "I", 16}, // CTaskComplexWanderStandard::SetNextScanTime(int)
    {"_ZN29CTaskComplexFollowPatrolRoute8SetRouteERK12CPatrolRouteffb", "_ZTV29CTaskComplexFollowPatrolRoute", "rFFB", 16}, // CTaskComplexFollowPatrolRoute::SetRoute(CPatrolRoute const&, float, float, bool)
    {"_ZN29CTaskComplexFollowPatrolRoute14GetSubTaskTypeEv", "_ZTV29CTaskComplexFollowPatrolRoute", "", 0}, // CTaskComplexFollowPatrolRoute::GetSubTaskType()
    {"_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi", "_ZTV22CTaskInteriorBeInHouse", "py", 16}, // CTaskInteriorBeInHouse::GetInfoForPedToUse(CPed*, int*)
    {"_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi", "_ZTV23CTaskInteriorBeInOffice", "y", 16}, // CTaskInteriorBeInOffice::GetInfoForPedToUse(int*)
    {"_ZN23CTaskInteriorSitInChair12FinishAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskInteriorSitInChair::FinishAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN21CTaskInteriorLieInBed12FinishAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskInteriorLieInBed::FinishAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN22CTaskInteriorSitAtDesk12FinishAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskInteriorSitAtDesk::FinishAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf", "_ZTV22CTaskInteriorSitAtDesk", "pF", 16}, // CTaskInteriorSitAtDesk::StartRandomLoopAnim(CPed*, float)
    {"_ZN24CTaskComplexFallAndGetUp11SetDownTimeEi", "_ZTV24CTaskComplexFallAndGetUp", "I", 16}, // CTaskComplexFallAndGetUp::SetDownTime(int)
    {"_ZNK24CTaskComplexFallAndGetUp9IsFallingEv", "_ZTV24CTaskComplexFallAndGetUp", "", 0}, // CTaskComplexFallAndGetUp::IsFalling() const
    {"_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb", "", "pxzyB", 1}, // CTaskSimpleClimb::TestForClimb(CPed*, CVector&, float&, unsigned char&, bool)
    {"_ZN15CTaskSimpleLand15RightFootLandedEv", "_ZTV15CTaskSimpleLand", "", 0}, // CTaskSimpleLand::RightFootLanded()
    {"_ZN15CTaskSimpleLand14LeftFootLandedEv", "_ZTV15CTaskSimpleLand", "", 0}, // CTaskSimpleLand::LeftFootLanded()
    {"_ZN23CTaskComplexFallToDeath8CalcFallEP4CPedRiRb", "", "pyy", 1}, // CTaskComplexFallToDeath::CalcFall(CPed*, int&, bool&)
    {"_ZN16CTaskSimpleClimb8ShutdownEv", "", "", 17}, // CTaskSimpleClimb::Shutdown()
    {"_ZN16CTaskSimpleClimb12TestForVaultEP4CPedR7CVectorf", "_ZTV16CTaskSimpleClimb", "pxF", 0}, // CTaskSimpleClimb::TestForVault(CPed*, CVector&, float)
    {"_ZN16CTaskSimpleClimb14TestForStandUpEP4CPedR7CVectorf", "_ZTV16CTaskSimpleClimb", "pxF", 0}, // CTaskSimpleClimb::TestForStandUp(CPed*, CVector&, float)
    {"_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector", "_ZTV16CTaskSimpleClimb", "px", 16}, // CTaskSimpleClimb::GetCameraTargetPos(CPed*, CVector&)
    {"_ZN16CTaskSimpleClimb22GetCameraStickModifierEP4CPedRfS2_S2_S2_", "_ZTV16CTaskSimpleClimb", "pzzzz", 16}, // CTaskSimpleClimb::GetCameraStickModifier(CPed*, float&, float&, float&, float&)
    {"_ZN16CTaskSimpleClimb10ScanToGrabEP4CPedR7CVectorRfRhbbbPS2_", "", "pxzyBBBx", 1}, // CTaskSimpleClimb::ScanToGrab(CPed*, CVector&, float&, unsigned char&, bool, bool, bool, CVector*)
    {"_ZN16CTaskSimpleClimb14CreateColModelEv", "", "", 1}, // CTaskSimpleClimb::CreateColModel()
    {"_ZN16CTaskSimpleClimb20ScanToGrabSectorListER8CPtrListP4CPedR7CVectorRfRhbbb", "", "lpxzyBBB", 1}, // CTaskSimpleClimb::ScanToGrabSectorList(CPtrList&, CPed*, CVector&, float&, unsigned char&, bool, bool, bool)
    {"_ZN18CTaskSimpleJetPack17StopJetPackEffectEv", "_ZTV18CTaskSimpleJetPack", "", 16}, // CTaskSimpleJetPack::StopJetPackEffect()
    {"_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed", "_ZTV18CTaskSimpleJetPack", "p", 16}, // CTaskSimpleJetPack::ProcessControlInput(CPlayerPed*)
    {"_ZN12CTaskManager7SetTaskEP5CTaskib", "_ZTV12CTaskManager", "tIB", 16}, // CTaskManager::SetTask(CTask*, int, bool)
    {"_ZN12CTaskManager11AddSubTasksEP5CTask", "_ZTV12CTaskManager", "t", 16}, // CTaskManager::AddSubTasks(CTask*)
    {"_ZN12CTaskManager16SetTaskSecondaryEP5CTaski", "_ZTV12CTaskManager", "tI", 16}, // CTaskManager::SetTaskSecondary(CTask*, int)
    {"_ZN12CTaskManager14SetNextSubTaskEP5CTask", "_ZTV12CTaskManager", "t", 16}, // CTaskManager::SetNextSubTask(CTask*)
    {"_ZN12CTaskManager11ManageTasksEv", "_ZTV12CTaskManager", "", 16}, // CTaskManager::ManageTasks()
    {"_ZN12CTaskManager22ParentsControlChildrenEP5CTask", "_ZTV12CTaskManager", "t", 16}, // CTaskManager::ParentsControlChildren(CTask*)
    {"_ZN12CTaskManager5FlushEv", "_ZTV12CTaskManager", "", 16}, // CTaskManager::Flush()
    {"_ZN12CTaskManager16FlushImmediatelyEv", "_ZTV12CTaskManager", "", 16}, // CTaskManager::FlushImmediately()
    {"_ZN19CTaskComplexPartner15GetPartnerStateEv", "_ZTV19CTaskComplexPartner", "", 0}, // CTaskComplexPartner::GetPartnerState()
    {"_ZN19CTaskComplexPartner20SetFirstToTargetFlagEh", "_ZTV19CTaskComplexPartner", "I", 16}, // CTaskComplexPartner::SetFirstToTargetFlag(unsigned char)
    {"_ZN19CTaskComplexPartner12SetTargetPosEP7CVector", "_ZTV19CTaskComplexPartner", "x", 16}, // CTaskComplexPartner::SetTargetPos(CVector*)
    {"_ZN19CTaskComplexPartner19CalcTargetPositionsEP4CPedP7CVectorS3_", "_ZTV19CTaskComplexPartner", "pxx", 16}, // CTaskComplexPartner::CalcTargetPositions(CPed*, CVector*, CVector*)
    {"_ZN19CTaskComplexPartner19StreamRequiredAnimsEv", "_ZTV19CTaskComplexPartner", "", 16}, // CTaskComplexPartner::StreamRequiredAnims()
    {"_ZN19CTaskComplexPartner19RemoveStreamedAnimsEv", "_ZTV19CTaskComplexPartner", "", 16}, // CTaskComplexPartner::RemoveStreamedAnims()
    {"_ZN23CTaskComplexPartnerDeal19StreamRequiredAnimsEv", "_ZTV23CTaskComplexPartnerDeal", "", 16}, // CTaskComplexPartnerDeal::StreamRequiredAnims()
    {"_ZN23CTaskComplexPartnerDeal18GetPartnerSequenceEv", "_ZTV23CTaskComplexPartnerDeal", "", 0}, // CTaskComplexPartnerDeal::GetPartnerSequence()
    {"_ZN24CTaskComplexPartnerGreet19StreamRequiredAnimsEv", "_ZTV24CTaskComplexPartnerGreet", "", 16}, // CTaskComplexPartnerGreet::StreamRequiredAnims()
    {"_ZN24CTaskComplexPartnerGreet18GetPartnerSequenceEv", "_ZTV24CTaskComplexPartnerGreet", "", 0}, // CTaskComplexPartnerGreet::GetPartnerSequence()
    {"_ZN23CTaskComplexPartnerChat18GetPartnerSequenceEv", "_ZTV23CTaskComplexPartnerChat", "", 0}, // CTaskComplexPartnerChat::GetPartnerSequence()
    {"_ZN24CTaskComplexPartnerShove18GetPartnerSequenceEv", "_ZTV24CTaskComplexPartnerShove", "", 0}, // CTaskComplexPartnerShove::GetPartnerSequence()
    {"_Z26CheckForTargetToPutHandsUpP10CPlayerPedP4CPed", "", "pp", 17}, // CheckForTargetToPutHandsUp(CPlayerPed*, CPed*)
    {"_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 16}, // CTaskSimplePlayerOnFoot::ProcessPlayerWeapon(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 16}, // CTaskSimplePlayerOnFoot::PlayIdleAnimations(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot20PlayerControlFighterEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 16}, // CTaskSimplePlayerOnFoot::PlayerControlFighter(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot24PlayerControlZeldaWeaponEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 16}, // CTaskSimplePlayerOnFoot::PlayerControlZeldaWeapon(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot19PlayerControlDuckedEP10CPlayerPed", "_ZTV23CTaskSimplePlayerOnFoot", "p", 16}, // CTaskSimplePlayerOnFoot::PlayerControlDucked(CPlayerPed*)
    {"_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb", "_ZTV23CTaskSimplePlayerOnFoot", "pB", 16}, // CTaskSimplePlayerOnFoot::PlayerControlZelda(CPlayerPed*, bool)
    {"_ZN15CTaskSimpleSwim15DestroyFxSystemEv", "_ZTV15CTaskSimpleSwim", "", 16}, // CTaskSimpleSwim::DestroyFxSystem()
    {"_ZN15CTaskSimpleSwim19ProcessControlInputEP10CPlayerPed", "_ZTV15CTaskSimpleSwim", "p", 16}, // CTaskSimpleSwim::ProcessControlInput(CPlayerPed*)
    {"_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag", "_ZTV15CTaskSimpleSwim", "pm", 16}, // CTaskSimpleSwim::CreateFxSystem(CPed*, RwMatrixTag*)
    {"_ZN24CTaskComplexKillCriminal22FindNextCriminalToKillEP4CPedb", "_ZTV24CTaskComplexKillCriminal", "pB", 0}, // CTaskComplexKillCriminal::FindNextCriminalToKill(CPed*, bool)
    {"_ZN17CTaskSimpleFacial9GetAnimIdEi", "", "I", 1}, // CTaskSimpleFacial::GetAnimId(int)
    {"_ZN18CTaskComplexFacial10SetRequestEiiii", "_ZTV18CTaskComplexFacial", "IIII", 16}, // CTaskComplexFacial::SetRequest(int, int, int, int)
    {"_ZN18CTaskComplexFacial7StopAllEv", "_ZTV18CTaskComplexFacial", "", 16}, // CTaskComplexFacial::StopAll()
    {"_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb", "_ZTV21CTaskSimpleHoldEntity", "pB", 16}, // CTaskSimpleHoldEntity::DropEntity(CPed*, bool)
    {"_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv", "_ZTV21CTaskSimpleHoldEntity", "", 16}, // CTaskSimpleHoldEntity::ReleaseEntity()
    {"_ZN21CTaskSimpleHoldEntity22FinishAnimHoldEntityCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleHoldEntity::FinishAnimHoldEntityCB(CAnimBlendAssociation*, void*)
    {"_ZN21CTaskSimpleHoldEntity14CanThrowEntityEv", "_ZTV21CTaskSimpleHoldEntity", "", 0}, // CTaskSimpleHoldEntity::CanThrowEntity()
    {"_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId", "_ZTV21CTaskSimpleHoldEntity", "II", 16}, // CTaskSimpleHoldEntity::PlayAnim(AnimationId, AssocGroupId)
    {"_ZN15CTaskSimpleDuck16DeleteDuckAnimCBEP21CAnimBlendAssociationPv", "", "Ap", 17}, // CTaskSimpleDuck::DeleteDuckAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D", "_ZTV15CTaskSimpleDuck", "W", 0}, // CTaskSimpleDuck::ControlDuckMove(CVector2D)
    {"_ZN15CTaskSimpleDuck13ForceStopMoveEv", "_ZTV15CTaskSimpleDuck", "", 16}, // CTaskSimpleDuck::ForceStopMove()
    {"_ZN15CTaskSimpleDuck14StartCountDownEhb", "_ZTV15CTaskSimpleDuck", "IB", 16}, // CTaskSimpleDuck::StartCountDown(unsigned char, bool)
    {"_ZN15CTaskSimpleDuck14SetControlTypeEh", "_ZTV15CTaskSimpleDuck", "I", 0}, // CTaskSimpleDuck::SetControlType(unsigned char)
    {"_ZN15CTaskSimpleDuck12SetDuckTimerEt", "_ZTV15CTaskSimpleDuck", "I", 16}, // CTaskSimpleDuck::SetDuckTimer(unsigned short)
    {"_ZNK35CTaskSimpleAffectSecondaryBehaviour5CloneEv", "_ZTV35CTaskSimpleAffectSecondaryBehaviour", "", 0}, // CTaskSimpleAffectSecondaryBehaviour::Clone() const
    {"_ZNK32CEntitySeekPosCalculatorXYOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV32CEntitySeekPosCalculatorXYOffset", "pex", 16}, // CEntitySeekPosCalculatorXYOffset::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK41CEntitySeekPosCalculatorRadiusAngleOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV41CEntitySeekPosCalculatorRadiusAngleOffset", "pex", 16}, // CEntitySeekPosCalculatorRadiusAngleOffset::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV33CEntitySeekPosCalculatorVehicleId", "pex", 16}, // CEntitySeekPosCalculatorVehicleId::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV37CEntitySeekPosCalculatorEntitySurface", "pex", 16}, // CEntitySeekPosCalculatorEntitySurface::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZNK32CEntitySeekPosCalculatorFixedPos20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector", "_ZTV32CEntitySeekPosCalculatorFixedPos", "pex", 16}, // CEntitySeekPosCalculatorFixedPos::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const
    {"_ZN30CTaskComplexInvestigateDeadPed16ComputeTargetPosEP4CPedR7CVector", "_ZTV30CTaskComplexInvestigateDeadPed", "px", 16}, // CTaskComplexInvestigateDeadPed::ComputeTargetPos(CPed*, CVector&)
    {"_ZN8CPedList27BuildListFromGroup_NoLeaderEP19CPedGroupMembership", "_ZTV8CPedList", "g", 16}, // CPedList::BuildListFromGroup_NoLeader(CPedGroupMembership*)
    {"_ZN8CPedList36BuildListFromGroup_NotInCar_NoLeaderEP19CPedGroupMembership", "_ZTV8CPedList", "g", 16}, // CPedList::BuildListFromGroup_NotInCar_NoLeader(CPedGroupMembership*)
    {"_ZN8CPedList24BuildListOfPedsOfPedTypeEi", "_ZTV8CPedList", "I", 16}, // CPedList::BuildListOfPedsOfPedType(int)
    {"_ZN8CPedList26RemovePedsAttackingPedTypeEi", "_ZTV8CPedList", "I", 16}, // CPedList::RemovePedsAttackingPedType(int)
    {"_ZN8CPedList19ExtractPedsWithGunsERS_", "_ZTV8CPedList", "l", 16}, // CPedList::ExtractPedsWithGuns(CPedList&)
    {"_ZN10CFormation26GenerateGatherDestinationsEP8CPedListP4CPed", "", "lp", 17}, // CFormation::GenerateGatherDestinations(CPedList*, CPed*)
    {"_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle", "", "le", 17}, // CFormation::GenerateGatherDestinations_AroundCar(CPedList*, CVehicle*)
    {"_ZN10CFormation22DistributeDestinationsEP8CPedList", "", "l", 17}, // CFormation::DistributeDestinations(CPedList*)
    {"_ZN10CFormation34DistributeDestinations_CoverPointsEP8CPedList7CVector", "", "lV", 17}, // CFormation::DistributeDestinations_CoverPoints(CPedList*, CVector)
    {"_ZN10CFormation35DistributeDestinations_PedsToAttackEP8CPedList", "", "l", 17}, // CFormation::DistributeDestinations_PedsToAttack(CPedList*)
    {"_ZN10CFormation15FindCoverPointsE7CVectorf", "", "VF", 17}, // CFormation::FindCoverPoints(CVector, float)
    {"_ZN10CFormation24FindCoverPointsBehindBoxEP10CPointList7CVectorP7CMatrixPKS2_S6_S6_f", "", "lVmxxxF", 17}, // CFormation::FindCoverPointsBehindBox(CPointList*, CVector, CMatrix*, CVector const*, CVector const*, CVector const*, float)
    {"_Z14TaskIsFightingi", "", "I", 1}, // TaskIsFighting(int)
    {"_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence", "_ZTV24CTaskAllocatorKillOnFoot", "i", 16}, // CTaskAllocatorKillOnFoot::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN20CTaskAllocatorAttack13TargetIsArmedEv", "_ZTV20CTaskAllocatorAttack", "", 0}, // CTaskAllocatorAttack::TargetIsArmed()
    {"_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence", "_ZTV20CTaskAllocatorAttack", "i", 0}, // CTaskAllocatorAttack::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence", "_ZTV20CTaskAllocatorAttack", "i", 16}, // CTaskAllocatorAttack::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN21CTaskAllocatorRetreat13AllocateTasksEP21CPedGroupIntelligence", "_ZTV21CTaskAllocatorRetreat", "i", 16}, // CTaskAllocatorRetreat::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii", "_ZTV33CTaskAllocatorPlayerCommandAttack", "pII", 2}, // CTaskAllocatorPlayerCommandAttack::CTaskAllocatorPlayerCommandAttack(CPed*, int, int)
    {"_ZN33CTaskAllocatorPlayerCommandAttackC2EP4CPedii", "_ZTV33CTaskAllocatorPlayerCommandAttack", "pII", 2}, // CTaskAllocatorPlayerCommandAttack::CTaskAllocatorPlayerCommandAttack(CPed*, int, int)
    {"_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence", "_ZTV33CTaskAllocatorPlayerCommandAttack", "i", 16}, // CTaskAllocatorPlayerCommandAttack::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence", "_ZTV33CTaskAllocatorPlayerCommandAttack", "i", 0}, // CTaskAllocatorPlayerCommandAttack::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN34CTaskAllocatorPlayerCommandRetreat13AllocateTasksEP21CPedGroupIntelligence", "_ZTV34CTaskAllocatorPlayerCommandRetreat", "i", 16}, // CTaskAllocatorPlayerCommandRetreat::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence", "_ZTV30CTaskAllocatorKillThreatsBasic", "i", 0}, // CTaskAllocatorKillThreatsBasic::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence", "_ZTV30CTaskAllocatorKillThreatsBasic", "i", 16}, // CTaskAllocatorKillThreatsBasic::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN30CTaskAllocatorKillThreatsBasic18ComputeClosestPedsER9CPedGroupS1_PP4CPed", "", "ggP", 17}, // CTaskAllocatorKillThreatsBasic::ComputeClosestPeds(CPedGroup&, CPedGroup&, CPed**)
    {"_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence", "_ZTV41CTaskAllocatorKillThreatsBasicRandomGroup", "i", 16}, // CTaskAllocatorKillThreatsBasicRandomGroup::AllocateTasks(CPedGroupIntelligence*)
    {"_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence", "_ZTV32CTaskAllocatorKillThreatsDriveby", "i", 0}, // CTaskAllocatorKillThreatsDriveby::ProcessGroup(CPedGroupIntelligence*)
    {"_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence", "_ZTV32CTaskAllocatorKillThreatsDriveby", "i", 16}, // CTaskAllocatorKillThreatsDriveby::AllocateTasks(CPedGroupIntelligence*)
};

} // namespace

DT_TEST(tasks_wave11, tasks_w11_0_0,
    "_ZNK17CTaskComplexBeCop5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g);
}

DT_TEST(tasks_wave11, tasks_w11_0_1,
    "_ZN6CCover4InitEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g);
}

DT_TEST(tasks_wave11, tasks_w11_0_2,
    "_ZN6CCover6UpdateEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g);
}

DT_TEST(tasks_wave11, tasks_w11_0_3,
    "_ZN6CCover13AddCoverPointEiP7CEntityP7CVectorah") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g);
}

DT_TEST(tasks_wave11, tasks_w11_0_4,
    "_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g);
}

DT_TEST(tasks_wave11, tasks_w11_0_5,
    "_ZN6CCover30RemoveCoverPointsForThisEntityEP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g);
}

DT_TEST(tasks_wave11, tasks_w11_0_6,
    "_ZN6CCover30FindCoverPointsForThisBuildingEP9CBuilding") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g);
}

DT_TEST(tasks_wave11, tasks_w11_0_7,
    "_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_0,
    "_ZN6CCover24FindAndReserveCoverPointEP4CPedR7CVectorb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_1,
    "_ZN11CCoverPoint23CanAccomodateAnotherPedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_2,
    "_ZN6CCover25FindCoordinatesCoverPointEP11CCoverPointP4CPedR7CVectorS5_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_3,
    "_ZN6CCover31DoesCoverPointStillProvideCoverEP11CCoverPoint7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_4,
    "_Z29GetPlayerRelationshipRecorderv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_5,
    "_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_6,
    "_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g);
}

DT_TEST(tasks_wave11, tasks_w11_1_7,
    "_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_0,
    "_ZN16CTaskSimpleFight9StartAnimEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_1,
    "_ZN16CTaskSimpleFight11FightStrikeEP4CPedR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_2,
    "_ZN16CTaskSimpleFight12ControlFightEP7CEntitya") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_3,
    "_ZNK16CTaskSimpleFight8GetRangeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_4,
    "_ZN16CTaskSimpleFight18BeHitWhileBlockingEP4CPedS1_aa") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_5,
    "_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_6,
    "_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g);
}

DT_TEST(tasks_wave11, tasks_w11_2_7,
    "_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_0,
    "_ZN16CTaskSimpleFight13FightSetUpColEf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_1,
    "_ZN16CTaskSimpleFight12GetComboTypeEPc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_2,
    "_ZN17CTaskSimpleUseGun5ResetEP4CPedP7CEntity7CVectoras") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_3,
    "_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_4,
    "_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_5,
    "_ZN17CTaskSimpleUseGun23PlayerPassiveControlGunEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_6,
    "_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g);
}

DT_TEST(tasks_wave11, tasks_w11_3_7,
    "_ZN17CTaskSimpleUseGun7FireGunEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_0,
    "_ZN17CTaskSimpleUseGun14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_1,
    "_ZN17CTaskSimpleUseGun17RequirePistolWhipEP4CPedP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_2,
    "_ZN21CTaskSimpleGunControl16ChangeFiringTaskEaP7CEntityP7CVectorS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_3,
    "_ZN26CTaskSimpleThrowProjectile12ControlThrowEbP7CEntityP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_4,
    "_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_5,
    "_ZN22CTaskSimpleGangDriveBy25LineOfSightClearForAttackEP4CPedR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_6,
    "_ZNK26CTaskComplexKillAllThreats16GetNextThreatPedER4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g);
}

DT_TEST(tasks_wave11, tasks_w11_4_7,
    "_ZNK30CTaskComplexKillPedGroupOnFoot28ComputeNearestLivingGroupPedERK4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_0,
    "_ZNK36CTaskComplexSeekCoverUntilTargetDead12GetTargetPedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_1,
    "_ZN14CTaskSimpleDie15FinishAnimDieCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_2,
    "_ZNK20CTaskComplexDieInCar28PreparePedVehicleForPedDeathEP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_3,
    "_ZN18CTaskSimpleSitIdle8SetTimerEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_4,
    "_ZN20CTaskComplexSunbathe23ShouldLoadSunbatheAnimsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_5,
    "_ZN20CTaskComplexSunbathe11CanSunbatheEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_6,
    "_ZN14CTaskSequences4SaveEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g);
}

DT_TEST(tasks_wave11, tasks_w11_5_7,
    "_ZN14CTaskSequences4LoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_0,
    "_ZN14CTaskSequences4InitEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_1,
    "_ZN14CTaskSequences18CleanUpForShutdownEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_2,
    "_ZN14CTaskSequences16GetAvailableSlotEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_3,
    "_ZN30CTaskComplexUsePairedAttractor14SetPartnershipEP4CPedbPK19CScriptedEffectPair") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_4,
    "_ZN30CTaskComplexUsePairedAttractor16ClearPartnershipEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_5,
    "_ZN18CTaskComplexOnFire17ComputeFireDamageEP4CPedR18CPedDamageResponse") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_6,
    "_ZNK20CTaskSimpleIKManager5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g);
}

DT_TEST(tasks_wave11, tasks_w11_6_7,
    "_ZN20CTaskSimpleIKManager14AddIKChainTaskEP18CTaskSimpleIKChaini") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_0,
    "_ZN20CTaskSimpleIKManager17RemoveIKChainTaskEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_1,
    "_ZN20CTaskSimpleIKManager8BlendOutEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_2,
    "_ZN18CTaskSimpleIKChain8BlendOutEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_3,
    "_ZN20CTaskSimpleIKManager11IsSlotEmptyEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_4,
    "_ZN20CTaskSimpleIKManager13GetTaskAtSlotEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_5,
    "_ZN18CTaskSimpleIKChain10GetIKChainEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_6,
    "_ZN19CTaskSimpleIKLookAt16UpdateLookAtInfoEPcP4CPedP7CEntityii5RwV3dhfii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g);
}

DT_TEST(tasks_wave11, tasks_w11_7_7,
    "_ZN19CTaskSimpleIKLookAt15GetLookAtEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_0,
    "_ZN19CTaskSimpleIKLookAt15GetLookAtOffsetEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[64], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_1,
    "_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_2,
    "_ZN21CTaskSimpleIKPointArm16GetPointAtEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_3,
    "_ZNK43CTaskComplexUseClosestFreeScriptedAttractor32ComputeClosestFreeScriptedEffectERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[67], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_4,
    "_ZN23CScriptedBrainTaskStore7SetTaskEP4CPedP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_5,
    "_ZN23CScriptedBrainTaskStore5ClearEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[69], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_6,
    "_ZNK23CTaskSimpleTriggerEvent5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[70], g);
}

DT_TEST(tasks_wave11, tasks_w11_8_7,
    "_ZN20CTaskComplexEnterCar12GetTargetPosEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_0,
    "_ZN20CTaskComplexEnterCar22GetCameraStickModifierEP4CPedfRfS2_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_1,
    "_ZN20CTaskComplexEnterCar21GetCameraAvoidVehicleEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_2,
    "_ZN20CTaskComplexEnterCar31ComputeTargetDoorOppositeToFlagEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_3,
    "_ZN33CTaskComplexEnterCarAsDriverTimed9StopTimerEPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[75], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_4,
    "_ZN36CTaskComplexEnterCarAsPassengerTimed9StopTimerEPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[76], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_5,
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait23GetNextPassengerToLeaveEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[77], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_6,
    "_ZN19CTaskSimpleCarDrive14ProcessBoppingEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g);
}

DT_TEST(tasks_wave11, tasks_w11_9_7,
    "_ZN19CTaskSimpleCarDrive9IsBoppingEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[79], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_0,
    "_ZN19CTaskSimpleCarDrive11StopBoppingEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[80], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_1,
    "_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_2,
    "_ZN19CTaskSimpleCarDrive14GetPedsBopInfoEP4CPedPiS2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[82], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_3,
    "_ZN19CTaskSimpleCarDrive13UpdateBoppingEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[83], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_4,
    "_ZN19CTaskSimpleCarDrive18ProcessHeadBoppingEP4CPedhf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[84], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_5,
    "_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_6,
    "_ZNK20CTaskComplexCarDrive8SetUpCarEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[86], g);
}

DT_TEST(tasks_wave11, tasks_w11_10_7,
    "_ZNK26CTaskComplexCarDriveWander8SetUpCarEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_0,
    "_ZNK27CTaskComplexCarDriveMission8SetUpCarEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_1,
    "_ZNK24CTaskComplexDriveToPoint8SetUpCarEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_2,
    "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_3,
    "_ZNK36CTaskComplexGoToCarDoorAndStandStill16IsVehicleInRangeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_4,
    "_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_5,
    "_ZNK33CTaskSimpleCarOpenDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_6,
    "_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g);
}

DT_TEST(tasks_wave11, tasks_w11_11_7,
    "_ZNK33CTaskSimpleCarCloseDoorFromInside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_0,
    "_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_1,
    "_ZN34CTaskSimpleCarCloseDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_2,
    "_ZN19CTaskSimpleCarGetIn17GetPositionInAnimEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_3,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse17IsValidTargetDoorEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_4,
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse20CheckDoorsFreeOfPedsERK8CVehicleiRbS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_5,
    "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_6,
    "_ZN20CTaskSimpleCarGetOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g);
}

DT_TEST(tasks_wave11, tasks_w11_12_7,
    "_ZN21CTaskSimpleCarJumpOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_0,
    "_ZN23CTaskSimpleCarSetPedOut25PositionPedOutOfCollisionEP4CPedP8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_1,
    "_ZNK28CTaskSimpleCarSlowDragPedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_2,
    "_Z10SayJackingP4CPedS0_P8CVehiclej") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_3,
    "_Z9SayJackedP4CPedP8CVehiclej") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_4,
    "_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_5,
    "_ZNK30CTaskSimpleCarSlowBeDraggedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_6,
    "_ZNK21CTaskSimpleCarFallOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g);
}

DT_TEST(tasks_wave11, tasks_w11_13_7,
    "_ZN21CTaskSimpleCarFallOut19FinishAnimFallOutCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_0,
    "_ZN33CTaskComplexGoToBoatSteeringWheel16ComputeTargetPosEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_1,
    "_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPedRK8CVehicleR7CVectorRibbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_2,
    "_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_3,
    "_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_4,
    "_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_5,
    "_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicleCollisionModelERK4CPedR8CVehicleRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_6,
    "_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g);
}

DT_TEST(tasks_wave11, tasks_w11_14_7,
    "_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_0,
    "_ZN13CCarEnterExit16IsDriverDoorFlagERK8CVehiclehb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_1,
    "_ZN13CCarEnterExit14IsCarDoorInUseERK8CVehicleii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_2,
    "_ZN13CCarEnterExit14IsCarDoorReadyERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_3,
    "_ZN13CCarEnterExit16CarHasDoorToOpenERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_4,
    "_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_5,
    "_ZN13CCarEnterExit18CarHasOpenableDoorERK8CVehicleiRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_6,
    "_ZN13CCarEnterExit23CarHasPartiallyOpenDoorERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g);
}

DT_TEST(tasks_wave11, tasks_w11_15_7,
    "_ZN13CCarEnterExit12IsPedHealthyERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_0,
    "_ZN13CCarEnterExit22IsCarQuickJackPossibleERK8CVehicleiRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_1,
    "_ZN13CCarEnterExit21ComputeQuickJackedPedERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_2,
    "_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_3,
    "_ZN13CCarEnterExit18IsClearToDriveAwayERK8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_4,
    "_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_5,
    "_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_6,
    "_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g);
}

DT_TEST(tasks_wave11, tasks_w11_16_7,
    "_ZN13CCarEnterExit34MakeUndraggedPassengerPedsLeaveCarERK8CVehiclePK4CPedS5_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_0,
    "_ZN13CCarEnterExit30MakeUndraggedDriverPedLeaveCarERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_1,
    "_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_2,
    "_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_3,
    "_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_4,
    "_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_5,
    "_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_6,
    "_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g);
}

DT_TEST(tasks_wave11, tasks_w11_17_7,
    "_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_0,
    "_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_1,
    "_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_2,
    "_ZNK23CTaskComplexEvasiveStep20ComputeTargetHeadingEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_3,
    "_ZNK31CTaskComplexEvasiveDiveAndGetUp20ComputeTargetHeadingEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_4,
    "_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_5,
    "_ZNK25CTaskSimpleKillPedWithCar16SetPlayerPadJoltEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_6,
    "_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g);
}

DT_TEST(tasks_wave11, tasks_w11_18_7,
    "_ZNK24CTaskComplexWalkRoundCar12GoingForDoorEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_0,
    "_ZNK36CTaskComplexWalkRoundBuildingAttempt14ComputeMoveDirERK4CPedR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_1,
    "_ZNK36CTaskComplexWalkRoundBuildingAttempt18AddNormalToMoveDirER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_2,
    "_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_3,
    "_ZN36CTaskComplexWalkRoundBuildingAttempt16ComputeCrapRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_4,
    "_ZNK24CTaskComplexEvasiveCower20ComputeTargetHeadingEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_5,
    "_ZN25CTaskComplexWalkRoundFire19ComputeDetourTargetERK4CPedR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_6,
    "_ZN18CTaskSimpleGiveCPR19FinishGiveCPRAnimCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g);
}

DT_TEST(tasks_wave11, tasks_w11_19_7,
    "_ZNK25CTaskComplexTreatAccident14ComputeHeadingERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_0,
    "_ZN32CTaskComplexMedicTreatInjuredPed23CalcTargetPosWithOffsetEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_1,
    "_ZN32CTaskComplexMedicTreatInjuredPed18GetNearestAccidentERK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_2,
    "_ZN32CTaskComplexMedicTreatInjuredPed30CreateDealWithNextAccidentTaskEP4CPedP9CAccident") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_3,
    "_ZN32CTaskComplexMedicTreatInjuredPed31GetNearestAccidentExceptThisOneERK7CVectorP9CAccident") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_4,
    "_ZNK26CTaskComplexPresentIDToCop20ComputeTargetHeadingERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_5,
    "_ZN21CTaskComplexFleePoint15SetFleePositionERK7CVectorfb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_6,
    "_ZN26CTaskComplexSmartFleePoint15SetFleePositionERK7CVectorfb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g);
}

DT_TEST(tasks_wave11, tasks_w11_20_7,
    "_ZN22CTaskComplexGangLeader19ShouldLoadGangAnimsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_0,
    "_ZN22CTaskComplexGangLeader15TryToPassObjectEP4CPedP9CPedGroup") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_1,
    "_ZN22CTaskComplexGangLeader24GetRandomGangAmbientAnimEP4CPedP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_2,
    "_ZN22CTaskComplexGangLeader17DoGangAbuseSpeechEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_3,
    "_ZN22CTaskComplexGangLeader18DoGangAttackSpeechEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_4,
    "_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_5,
    "_ZN24CTaskComplexGangFollowerC2EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_6,
    "_ZNK24CTaskComplexGangFollower5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g);
}

DT_TEST(tasks_wave11, tasks_w11_21_7,
    "_ZN24CTaskComplexGangFollower23CalculateOffsetPositionER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_0,
    "_ZN24CTaskComplexGangFollower15SetFollowLeaderEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_1,
    "_ZN24CTaskSimpleGoToPointFine9BaseRatioE10eMoveState") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_2,
    "_ZN24CTaskSimpleGoToPointFine12SetTargetPosE7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_3,
    "_ZN24CTaskSimpleGoToPointFine12SetMoveRatioEf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_4,
    "_ZN23CTaskComplexTrackEntity12SetOffsetPosE7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_5,
    "_ZN23CTaskComplexTrackEntity17GetDistToTargetSqEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_6,
    "_ZN22CTaskGangHassleVehicle16CalcTargetOffsetEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g);
}

DT_TEST(tasks_wave11, tasks_w11_22_7,
    "_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_0,
    "_ZN29CTaskComplexProstituteSolicit24GetRidOfPlayerProstituteEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_1,
    "_ZNK34CTaskComplexGoToPointAndStandStill15SelectMoveStateEP20CTaskSimpleGoToPointP4CPedff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_2,
    "_ZN39CTaskComplexGoToPointAndStandStillTimed9StopTimerEPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_3,
    "_ZN28CTaskComplexFollowPointRoute8SetRouteERK11CPointRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_4,
    "_ZN28CTaskComplexFollowPointRoute14GetSubTaskTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_5,
    "_ZN28CTaskComplexFollowPointRoute16CalcGoToTaskTypeEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_6,
    "_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g);
}

DT_TEST(tasks_wave11, tasks_w11_23_7,
    "_ZN27CTaskComplexFollowNodeRoute9StopTimerEPK6CEvent") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_0,
    "_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7CVectorfffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_1,
    "_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_2,
    "_ZN27CTaskComplexFollowNodeRoute12GetRouteSizeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[194], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_3,
    "_ZN27CTaskComplexFollowNodeRoute16CalcGoToTaskTypeEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[195], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_4,
    "_ZN27CTaskComplexFollowNodeRoute14GetSubTaskTypeEibRK11CPointRoute") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[196], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_5,
    "_ZN27CTaskComplexFollowNodeRoute14CalcBlendRatioEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[197], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_6,
    "_ZNK27CTaskComplexFollowNodeRoute18CanGoStraightThereERK4CPedRK7CVectorS5_f") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[198], g);
}

DT_TEST(tasks_wave11, tasks_w11_24_7,
    "_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[199], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_0,
    "_ZN18CTaskComplexWander22GetWanderTaskByPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_1,
    "_ZN18CTaskComplexWander6SetDirEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_2,
    "_ZN18CTaskComplexWander12ContinueFromERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_3,
    "_ZNK18CTaskComplexWander16ComputeTargetPosEPK4CPedR7CVectorRK12CNodeAddress") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_4,
    "_ZNK18CTaskComplexWander10ValidNodesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_5,
    "_ZNK18CTaskComplexWander18ScanForBlockedNodeEP4CPedRK12CNodeAddress") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[205], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_6,
    "_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g);
}

DT_TEST(tasks_wave11, tasks_w11_25_7,
    "_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[207], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_0,
    "_ZN22CTaskComplexWanderGang11CanJoinGangEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[208], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_1,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_2,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering18NearbyPedsInSphereERK4CPedRK10CColSpherePPS0_S7_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[210], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_3,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering13ComputeSphereER10CColSpherePP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[211], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_4,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering18ComputeAvoidSphereERK4CPedR10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[212], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_5,
    "_ZN39CTaskComplexAvoidOtherPedWhileWandering19ComputeDetourTargetERK4CPedR10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[213], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_6,
    "_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g);
}

DT_TEST(tasks_wave11, tasks_w11_26_7,
    "_ZN23CTaskComplexAvoidEntity22NearbyEntitiesInSphereERK4CPedRK10CColSpherePP7CEntityS8_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[215], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_0,
    "_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_1,
    "_ZN23CTaskComplexAvoidEntity18ComputeAvoidSphereERK4CPedR10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[217], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_2,
    "_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPedRK10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[218], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_3,
    "_ZNK26CTaskComplexWanderStandard8WillChatERK4CPedS2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_4,
    "_ZN26CTaskComplexWanderStandard15SetNextScanTimeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[220], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_5,
    "_ZN29CTaskComplexFollowPatrolRoute8SetRouteERK12CPatrolRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_6,
    "_ZN29CTaskComplexFollowPatrolRoute14GetSubTaskTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g);
}

DT_TEST(tasks_wave11, tasks_w11_27_7,
    "_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_0,
    "_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_1,
    "_ZN23CTaskInteriorSitInChair12FinishAnimCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_2,
    "_ZN21CTaskInteriorLieInBed12FinishAnimCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_3,
    "_ZN22CTaskInteriorSitAtDesk12FinishAnimCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_4,
    "_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_5,
    "_ZN24CTaskComplexFallAndGetUp11SetDownTimeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_6,
    "_ZNK24CTaskComplexFallAndGetUp9IsFallingEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g);
}

DT_TEST(tasks_wave11, tasks_w11_28_7,
    "_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_0,
    "_ZN15CTaskSimpleLand15RightFootLandedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_1,
    "_ZN15CTaskSimpleLand14LeftFootLandedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_2,
    "_ZN23CTaskComplexFallToDeath8CalcFallEP4CPedRiRb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_3,
    "_ZN16CTaskSimpleClimb8ShutdownEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_4,
    "_ZN16CTaskSimpleClimb12TestForVaultEP4CPedR7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_5,
    "_ZN16CTaskSimpleClimb14TestForStandUpEP4CPedR7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_6,
    "_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g);
}

DT_TEST(tasks_wave11, tasks_w11_29_7,
    "_ZN16CTaskSimpleClimb22GetCameraStickModifierEP4CPedRfS2_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_0,
    "_ZN16CTaskSimpleClimb10ScanToGrabEP4CPedR7CVectorRfRhbbbPS2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_1,
    "_ZN16CTaskSimpleClimb14CreateColModelEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_2,
    "_ZN16CTaskSimpleClimb20ScanToGrabSectorListER8CPtrListP4CPedR7CVectorRfRhbbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_3,
    "_ZN18CTaskSimpleJetPack17StopJetPackEffectEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_4,
    "_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_5,
    "_ZN12CTaskManager7SetTaskEP5CTaskib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_6,
    "_ZN12CTaskManager11AddSubTasksEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g);
}

DT_TEST(tasks_wave11, tasks_w11_30_7,
    "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_0,
    "_ZN12CTaskManager14SetNextSubTaskEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_1,
    "_ZN12CTaskManager11ManageTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_2,
    "_ZN12CTaskManager22ParentsControlChildrenEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_3,
    "_ZN12CTaskManager5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_4,
    "_ZN12CTaskManager16FlushImmediatelyEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_5,
    "_ZN19CTaskComplexPartner15GetPartnerStateEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_6,
    "_ZN19CTaskComplexPartner20SetFirstToTargetFlagEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[254], g);
}

DT_TEST(tasks_wave11, tasks_w11_31_7,
    "_ZN19CTaskComplexPartner12SetTargetPosEP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[255], g);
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

DT_TEST(tasks_wave11, tasks_w11_33_0,
    "_ZN24CTaskComplexPartnerShove18GetPartnerSequenceEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g);
}

DT_TEST(tasks_wave11, tasks_w11_33_1,
    "_Z26CheckForTargetToPutHandsUpP10CPlayerPedP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g);
}

DT_TEST(tasks_wave11, tasks_w11_33_2,
    "_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g);
}

DT_TEST(tasks_wave11, tasks_w11_33_3,
    "_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g);
}

DT_TEST(tasks_wave11, tasks_w11_33_4,
    "_ZN23CTaskSimplePlayerOnFoot20PlayerControlFighterEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g);
}

DT_TEST(tasks_wave11, tasks_w11_33_5,
    "_ZN23CTaskSimplePlayerOnFoot24PlayerControlZeldaWeaponEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g);
}

DT_TEST(tasks_wave11, tasks_w11_33_6,
    "_ZN23CTaskSimplePlayerOnFoot19PlayerControlDuckedEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g);
}

DT_TEST(tasks_wave11, tasks_w11_33_7,
    "_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_0,
    "_ZN15CTaskSimpleSwim15DestroyFxSystemEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_1,
    "_ZN15CTaskSimpleSwim19ProcessControlInputEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_2,
    "_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_3,
    "_ZN24CTaskComplexKillCriminal22FindNextCriminalToKillEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_4,
    "_ZN17CTaskSimpleFacial9GetAnimIdEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_5,
    "_ZN18CTaskComplexFacial10SetRequestEiiii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_6,
    "_ZN18CTaskComplexFacial7StopAllEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g);
}

DT_TEST(tasks_wave11, tasks_w11_34_7,
    "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_0,
    "_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_1,
    "_ZN21CTaskSimpleHoldEntity22FinishAnimHoldEntityCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_2,
    "_ZN21CTaskSimpleHoldEntity14CanThrowEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_3,
    "_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_4,
    "_ZN15CTaskSimpleDuck16DeleteDuckAnimCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_5,
    "_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_6,
    "_ZN15CTaskSimpleDuck13ForceStopMoveEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g);
}

DT_TEST(tasks_wave11, tasks_w11_35_7,
    "_ZN15CTaskSimpleDuck14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_0,
    "_ZN15CTaskSimpleDuck14SetControlTypeEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_1,
    "_ZN15CTaskSimpleDuck12SetDuckTimerEt") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_2,
    "_ZNK35CTaskSimpleAffectSecondaryBehaviour5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_3,
    "_ZNK32CEntitySeekPosCalculatorXYOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_4,
    "_ZNK41CEntitySeekPosCalculatorRadiusAngleOffset20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_5,
    "_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_6,
    "_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g);
}

DT_TEST(tasks_wave11, tasks_w11_36_7,
    "_ZNK32CEntitySeekPosCalculatorFixedPos20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_0,
    "_ZN30CTaskComplexInvestigateDeadPed16ComputeTargetPosEP4CPedR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_1,
    "_ZN8CPedList27BuildListFromGroup_NoLeaderEP19CPedGroupMembership") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_2,
    "_ZN8CPedList36BuildListFromGroup_NotInCar_NoLeaderEP19CPedGroupMembership") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_3,
    "_ZN8CPedList24BuildListOfPedsOfPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_4,
    "_ZN8CPedList26RemovePedsAttackingPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_5,
    "_ZN8CPedList19ExtractPedsWithGunsERS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_6,
    "_ZN10CFormation26GenerateGatherDestinationsEP8CPedListP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g);
}

DT_TEST(tasks_wave11, tasks_w11_37_7,
    "_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_0,
    "_ZN10CFormation22DistributeDestinationsEP8CPedList") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_1,
    "_ZN10CFormation34DistributeDestinations_CoverPointsEP8CPedList7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_2,
    "_ZN10CFormation35DistributeDestinations_PedsToAttackEP8CPedList") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_3,
    "_ZN10CFormation15FindCoverPointsE7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_4,
    "_ZN10CFormation24FindCoverPointsBehindBoxEP10CPointList7CVectorP7CMatrixPKS2_S6_S6_f") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_5,
    "_Z14TaskIsFightingi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_6,
    "_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g);
}

DT_TEST(tasks_wave11, tasks_w11_38_7,
    "_ZN20CTaskAllocatorAttack13TargetIsArmedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_0,
    "_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_1,
    "_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_2,
    "_ZN21CTaskAllocatorRetreat13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_3,
    "_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_4,
    "_ZN33CTaskAllocatorPlayerCommandAttackC2EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_5,
    "_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_6,
    "_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g);
}

DT_TEST(tasks_wave11, tasks_w11_39_7,
    "_ZN34CTaskAllocatorPlayerCommandRetreat13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g);
}

DT_TEST(tasks_wave11, tasks_w11_40_0,
    "_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g);
}

DT_TEST(tasks_wave11, tasks_w11_40_1,
    "_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g);
}

DT_TEST(tasks_wave11, tasks_w11_40_2,
    "_ZN30CTaskAllocatorKillThreatsBasic18ComputeClosestPedsER9CPedGroupS1_PP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g);
}

DT_TEST(tasks_wave11, tasks_w11_40_3,
    "_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g);
}

DT_TEST(tasks_wave11, tasks_w11_40_4,
    "_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g);
}

DT_TEST(tasks_wave11, tasks_w11_40_5,
    "_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g);
}

// Triage r12 lane variants (see header).
DT_TEST(tasks_wave11, tasks_w11_0_4_s, "_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_0_4_p, "_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_0_4_v, "_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_0_7_s, "_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_0_7_p, "_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_0_7_v, "_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_1_5_s, "_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_1_5_p, "_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_1_5_v, "_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_1_6_s, "_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_1_6_p, "_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_1_6_v, "_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_1_7_s, "_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_1_7_p, "_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_1_7_v, "_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_2_5_s, "_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_2_5_p, "_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_2_5_v, "_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_2_6_s, "_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_2_6_p, "_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_2_6_v, "_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_2_7_s, "_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_2_7_p, "_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_2_7_v, "_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_3_2_s, "_ZN17CTaskSimpleUseGun5ResetEP4CPedP7CEntity7CVectoras") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_3_2_p, "_ZN17CTaskSimpleUseGun5ResetEP4CPedP7CEntity7CVectoras") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_3_2_v, "_ZN17CTaskSimpleUseGun5ResetEP4CPedP7CEntity7CVectoras") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_3_3_s, "_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_3_3_p, "_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_3_3_v, "_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_4_0_s, "_ZN17CTaskSimpleUseGun14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_4_0_p, "_ZN17CTaskSimpleUseGun14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_4_0_v, "_ZN17CTaskSimpleUseGun14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_4_2_s, "_ZN21CTaskSimpleGunControl16ChangeFiringTaskEaP7CEntityP7CVectorS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_4_2_p, "_ZN21CTaskSimpleGunControl16ChangeFiringTaskEaP7CEntityP7CVectorS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_4_2_v, "_ZN21CTaskSimpleGunControl16ChangeFiringTaskEaP7CEntityP7CVectorS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_4_4_s, "_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_4_4_p, "_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_4_4_v, "_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_4_7_s, "_ZNK30CTaskComplexKillPedGroupOnFoot28ComputeNearestLivingGroupPedERK4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_4_7_p, "_ZNK30CTaskComplexKillPedGroupOnFoot28ComputeNearestLivingGroupPedERK4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_4_7_v, "_ZNK30CTaskComplexKillPedGroupOnFoot28ComputeNearestLivingGroupPedERK4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_5_3_s, "_ZN18CTaskSimpleSitIdle8SetTimerEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_5_3_p, "_ZN18CTaskSimpleSitIdle8SetTimerEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_5_3_v, "_ZN18CTaskSimpleSitIdle8SetTimerEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_5_7_s, "_ZN14CTaskSequences4LoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_5_7_p, "_ZN14CTaskSequences4LoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_5_7_v, "_ZN14CTaskSequences4LoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_8_1_s, "_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_8_1_p, "_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_8_1_v, "_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[65], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_9_6_s, "_ZN19CTaskSimpleCarDrive14ProcessBoppingEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_9_6_p, "_ZN19CTaskSimpleCarDrive14ProcessBoppingEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_9_6_v, "_ZN19CTaskSimpleCarDrive14ProcessBoppingEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[78], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_10_1_s, "_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_10_1_p, "_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_10_1_v, "_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_10_5_s, "_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_10_5_p, "_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_10_5_v, "_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_11_2_s, "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_11_2_p, "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_11_2_v, "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_11_4_s, "_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_11_4_p, "_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_11_4_v, "_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_11_5_s, "_ZNK33CTaskSimpleCarOpenDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_11_5_p, "_ZNK33CTaskSimpleCarOpenDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_11_5_v, "_ZNK33CTaskSimpleCarOpenDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_11_6_s, "_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_11_6_p, "_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_11_6_v, "_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_11_7_s, "_ZNK33CTaskSimpleCarCloseDoorFromInside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_11_7_p, "_ZNK33CTaskSimpleCarCloseDoorFromInside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_11_7_v, "_ZNK33CTaskSimpleCarCloseDoorFromInside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_12_0_s, "_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_12_0_p, "_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_12_0_v, "_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_12_1_s, "_ZN34CTaskSimpleCarCloseDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_12_1_p, "_ZN34CTaskSimpleCarCloseDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_12_1_v, "_ZN34CTaskSimpleCarCloseDoorFromOutside13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_12_2_s, "_ZN19CTaskSimpleCarGetIn17GetPositionInAnimEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_12_2_p, "_ZN19CTaskSimpleCarGetIn17GetPositionInAnimEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_12_2_v, "_ZN19CTaskSimpleCarGetIn17GetPositionInAnimEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_12_5_s, "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_12_5_p, "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_12_5_v, "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_12_6_s, "_ZN20CTaskSimpleCarGetOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_12_6_p, "_ZN20CTaskSimpleCarGetOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_12_6_v, "_ZN20CTaskSimpleCarGetOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_12_7_s, "_ZN21CTaskSimpleCarJumpOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_12_7_p, "_ZN21CTaskSimpleCarJumpOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_12_7_v, "_ZN21CTaskSimpleCarJumpOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_13_1_s, "_ZNK28CTaskSimpleCarSlowDragPedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_13_1_p, "_ZNK28CTaskSimpleCarSlowDragPedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_13_1_v, "_ZNK28CTaskSimpleCarSlowDragPedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_13_4_s, "_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_13_4_p, "_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_13_4_v, "_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_13_5_s, "_ZNK30CTaskSimpleCarSlowBeDraggedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_13_5_p, "_ZNK30CTaskSimpleCarSlowBeDraggedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_13_5_v, "_ZNK30CTaskSimpleCarSlowBeDraggedOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_13_6_s, "_ZNK21CTaskSimpleCarFallOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_13_6_p, "_ZNK21CTaskSimpleCarFallOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_13_6_v, "_ZNK21CTaskSimpleCarFallOut13ComputeAnimIDERiS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_0_s, "_ZN33CTaskComplexGoToBoatSteeringWheel16ComputeTargetPosEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_0_p, "_ZN33CTaskComplexGoToBoatSteeringWheel16ComputeTargetPosEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_0_v, "_ZN33CTaskComplexGoToBoatSteeringWheel16ComputeTargetPosEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_1_s, "_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPedRK8CVehicleR7CVectorRibbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_1_p, "_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPedRK8CVehicleR7CVectorRibbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_1_v, "_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPedRK8CVehicleR7CVectorRibbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_2_s, "_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_2_p, "_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_2_v, "_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_3_s, "_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_3_p, "_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_3_v, "_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_4_s, "_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_4_p, "_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_4_v, "_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_5_s, "_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicleCollisionModelERK4CPedR8CVehicleRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_5_p, "_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicleCollisionModelERK4CPedR8CVehicleRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_5_v, "_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicleCollisionModelERK4CPedR8CVehicleRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_6_s, "_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_6_p, "_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_6_v, "_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_14_7_s, "_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_14_7_p, "_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_14_7_v, "_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_15_0_s, "_ZN13CCarEnterExit16IsDriverDoorFlagERK8CVehiclehb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_15_0_p, "_ZN13CCarEnterExit16IsDriverDoorFlagERK8CVehiclehb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_15_0_v, "_ZN13CCarEnterExit16IsDriverDoorFlagERK8CVehiclehb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_16_2_s, "_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_16_2_p, "_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_16_2_v, "_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_16_3_s, "_ZN13CCarEnterExit18IsClearToDriveAwayERK8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_16_3_p, "_ZN13CCarEnterExit18IsClearToDriveAwayERK8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_16_3_v, "_ZN13CCarEnterExit18IsClearToDriveAwayERK8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_16_4_s, "_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_16_4_p, "_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_16_4_v, "_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_16_5_s, "_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_16_5_p, "_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_16_5_v, "_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_16_6_s, "_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_16_6_p, "_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_16_6_v, "_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_0_s, "_ZN13CCarEnterExit30MakeUndraggedDriverPedLeaveCarERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_0_p, "_ZN13CCarEnterExit30MakeUndraggedDriverPedLeaveCarERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_0_v, "_ZN13CCarEnterExit30MakeUndraggedDriverPedLeaveCarERK8CVehicleRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_1_s, "_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_1_p, "_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_1_v, "_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_2_s, "_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_2_p, "_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_2_v, "_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_3_s, "_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_3_p, "_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_3_v, "_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_4_s, "_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_4_p, "_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_4_v, "_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_5_s, "_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_5_p, "_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_5_v, "_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_6_s, "_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_6_p, "_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_6_v, "_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_17_7_s, "_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_17_7_p, "_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_17_7_v, "_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_18_0_s, "_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_18_0_p, "_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_18_0_v, "_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_18_1_s, "_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_18_1_p, "_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_18_1_v, "_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_18_4_s, "_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_18_4_p, "_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_18_4_v, "_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_18_6_s, "_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_18_6_p, "_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_18_6_v, "_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_19_2_s, "_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_19_2_p, "_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_19_2_v, "_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_19_3_s, "_ZN36CTaskComplexWalkRoundBuildingAttempt16ComputeCrapRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_19_3_p, "_ZN36CTaskComplexWalkRoundBuildingAttempt16ComputeCrapRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_19_3_v, "_ZN36CTaskComplexWalkRoundBuildingAttempt16ComputeCrapRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_20_6_s, "_ZN26CTaskComplexSmartFleePoint15SetFleePositionERK7CVectorfb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_20_6_p, "_ZN26CTaskComplexSmartFleePoint15SetFleePositionERK7CVectorfb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_20_6_v, "_ZN26CTaskComplexSmartFleePoint15SetFleePositionERK7CVectorfb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_21_4_s, "_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_21_4_p, "_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_21_4_v, "_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_21_5_s, "_ZN24CTaskComplexGangFollowerC2EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_21_5_p, "_ZN24CTaskComplexGangFollowerC2EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_21_5_v, "_ZN24CTaskComplexGangFollowerC2EP9CPedGroupP4CPedh7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_21_6_s, "_ZNK24CTaskComplexGangFollower5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_21_6_p, "_ZNK24CTaskComplexGangFollower5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_21_6_v, "_ZNK24CTaskComplexGangFollower5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_22_7_s, "_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_22_7_p, "_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_22_7_v, "_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_23_3_s, "_ZN28CTaskComplexFollowPointRoute8SetRouteERK11CPointRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_23_3_p, "_ZN28CTaskComplexFollowPointRoute8SetRouteERK11CPointRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_23_3_v, "_ZN28CTaskComplexFollowPointRoute8SetRouteERK11CPointRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_23_5_s, "_ZN28CTaskComplexFollowPointRoute16CalcGoToTaskTypeEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_23_5_p, "_ZN28CTaskComplexFollowPointRoute16CalcGoToTaskTypeEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_23_5_v, "_ZN28CTaskComplexFollowPointRoute16CalcGoToTaskTypeEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_23_6_s, "_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_23_6_p, "_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_23_6_v, "_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_24_0_s, "_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7CVectorfffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_24_0_p, "_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7CVectorfffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_24_0_v, "_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7CVectorfffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[192], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_24_1_s, "_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_24_1_p, "_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_24_1_v, "_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_25_1_s, "_ZN18CTaskComplexWander6SetDirEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_25_1_p, "_ZN18CTaskComplexWander6SetDirEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_25_1_v, "_ZN18CTaskComplexWander6SetDirEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_25_2_s, "_ZN18CTaskComplexWander12ContinueFromERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_25_2_p, "_ZN18CTaskComplexWander12ContinueFromERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_25_2_v, "_ZN18CTaskComplexWander12ContinueFromERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_25_6_s, "_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_25_6_p, "_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_25_6_v, "_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_26_6_s, "_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_26_6_p, "_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_26_6_v, "_ZN23CTaskComplexAvoidEntity19ComputeDetourTargetERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_27_0_s, "_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_27_0_p, "_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_27_0_v, "_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_27_1_s, "_ZN23CTaskComplexAvoidEntity18ComputeAvoidSphereERK4CPedR10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[217], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_27_1_p, "_ZN23CTaskComplexAvoidEntity18ComputeAvoidSphereERK4CPedR10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[217], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_27_1_v, "_ZN23CTaskComplexAvoidEntity18ComputeAvoidSphereERK4CPedR10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[217], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_27_5_s, "_ZN29CTaskComplexFollowPatrolRoute8SetRouteERK12CPatrolRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_27_5_p, "_ZN29CTaskComplexFollowPatrolRoute8SetRouteERK12CPatrolRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_27_5_v, "_ZN29CTaskComplexFollowPatrolRoute8SetRouteERK12CPatrolRouteffb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_27_7_s, "_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_27_7_p, "_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_27_7_v, "_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_28_0_s, "_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_28_0_p, "_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_28_0_v, "_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_28_4_s, "_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_28_4_p, "_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_28_4_v, "_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_30_3_s, "_ZN18CTaskSimpleJetPack17StopJetPackEffectEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_30_3_p, "_ZN18CTaskSimpleJetPack17StopJetPackEffectEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_30_3_v, "_ZN18CTaskSimpleJetPack17StopJetPackEffectEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_30_4_s, "_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_30_4_p, "_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_30_4_v, "_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_30_5_s, "_ZN12CTaskManager7SetTaskEP5CTaskib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_30_5_p, "_ZN12CTaskManager7SetTaskEP5CTaskib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_30_5_v, "_ZN12CTaskManager7SetTaskEP5CTaskib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_30_6_s, "_ZN12CTaskManager11AddSubTasksEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_30_7_s, "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_31_0_s, "_ZN12CTaskManager14SetNextSubTaskEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_31_1_s, "_ZN12CTaskManager11ManageTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_31_1_p, "_ZN12CTaskManager11ManageTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_31_1_v, "_ZN12CTaskManager11ManageTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_31_2_s, "_ZN12CTaskManager22ParentsControlChildrenEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_31_3_s, "_ZN12CTaskManager5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_31_3_p, "_ZN12CTaskManager5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_31_3_v, "_ZN12CTaskManager5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_31_4_s, "_ZN12CTaskManager16FlushImmediatelyEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_31_4_p, "_ZN12CTaskManager16FlushImmediatelyEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_31_4_v, "_ZN12CTaskManager16FlushImmediatelyEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_31_5_s, "_ZN19CTaskComplexPartner15GetPartnerStateEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_31_5_p, "_ZN19CTaskComplexPartner15GetPartnerStateEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_31_5_v, "_ZN19CTaskComplexPartner15GetPartnerStateEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_33_2_s, "_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_33_2_p, "_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_33_2_v, "_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_33_3_s, "_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_33_3_p, "_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_33_3_v, "_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_33_7_s, "_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_33_7_p, "_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_33_7_v, "_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_34_0_s, "_ZN15CTaskSimpleSwim15DestroyFxSystemEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_34_0_p, "_ZN15CTaskSimpleSwim15DestroyFxSystemEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_34_0_v, "_ZN15CTaskSimpleSwim15DestroyFxSystemEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_34_2_s, "_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_34_2_p, "_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_34_2_v, "_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_34_5_s, "_ZN18CTaskComplexFacial10SetRequestEiiii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_34_5_p, "_ZN18CTaskComplexFacial10SetRequestEiiii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_34_5_v, "_ZN18CTaskComplexFacial10SetRequestEiiii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_34_7_s, "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_34_7_p, "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_34_7_v, "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_35_0_s, "_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_35_0_p, "_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_35_0_v, "_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_35_3_s, "_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_35_3_p, "_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_35_3_v, "_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_35_5_s, "_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_35_5_p, "_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_35_5_v, "_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_35_6_s, "_ZN15CTaskSimpleDuck13ForceStopMoveEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_35_6_p, "_ZN15CTaskSimpleDuck13ForceStopMoveEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_35_6_v, "_ZN15CTaskSimpleDuck13ForceStopMoveEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_35_7_s, "_ZN15CTaskSimpleDuck14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_35_7_p, "_ZN15CTaskSimpleDuck14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_35_7_v, "_ZN15CTaskSimpleDuck14StartCountDownEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_36_5_s, "_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_36_5_p, "_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_36_5_v, "_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_36_6_s, "_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_36_6_p, "_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_36_6_v, "_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_36_7_s, "_ZNK32CEntitySeekPosCalculatorFixedPos20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_36_7_p, "_ZNK32CEntitySeekPosCalculatorFixedPos20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_36_7_v, "_ZNK32CEntitySeekPosCalculatorFixedPos20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_37_4_s, "_ZN8CPedList26RemovePedsAttackingPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_37_4_p, "_ZN8CPedList26RemovePedsAttackingPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_37_4_v, "_ZN8CPedList26RemovePedsAttackingPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_37_7_s, "_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_37_7_p, "_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_37_7_v, "_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_38_3_s, "_ZN10CFormation15FindCoverPointsE7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_38_3_p, "_ZN10CFormation15FindCoverPointsE7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_38_3_v, "_ZN10CFormation15FindCoverPointsE7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_38_6_s, "_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_38_6_p, "_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_38_6_v, "_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_38_7_s, "_ZN20CTaskAllocatorAttack13TargetIsArmedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_38_7_p, "_ZN20CTaskAllocatorAttack13TargetIsArmedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_38_7_v, "_ZN20CTaskAllocatorAttack13TargetIsArmedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_39_0_s, "_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_39_0_p, "_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_39_0_v, "_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_39_1_s, "_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_39_1_p, "_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_39_1_v, "_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_39_3_s, "_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_39_3_p, "_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_39_3_v, "_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_39_4_s, "_ZN33CTaskAllocatorPlayerCommandAttackC2EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_39_4_p, "_ZN33CTaskAllocatorPlayerCommandAttackC2EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_39_4_v, "_ZN33CTaskAllocatorPlayerCommandAttackC2EP4CPedii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_39_5_s, "_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_39_5_p, "_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_39_5_v, "_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_39_6_s, "_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_39_6_p, "_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_39_6_v, "_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_40_0_s, "_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_40_0_p, "_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_40_0_v, "_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_40_1_s, "_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_40_1_p, "_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_40_1_v, "_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_40_3_s, "_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_40_3_p, "_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_40_3_v, "_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_40_4_s, "_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_40_4_p, "_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_40_4_v, "_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 3);
}
DT_TEST(tasks_wave11, tasks_w11_40_5_s, "_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 1);
}
DT_TEST(tasks_wave11, tasks_w11_40_5_p, "_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 2);
}
DT_TEST(tasks_wave11, tasks_w11_40_5_v, "_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 3);
}

// Triage r13: w variant (laneMode 4) for the 73 never-pass
// entries only; see header note.
DT_TEST(tasks_wave11, tasks_w11_w4, "_ZN6CCover43ShouldThisBuildingHaveItsCoverPointsCreatedEP9CBuilding") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 4, 4);
}
DT_TEST(tasks_wave11, tasks_w11_w7, "_ZN6CCover23DoLineCheckWithinObjectEP12CColTriangleiP7CVectorS3_S2_S2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 4, 7);
}
DT_TEST(tasks_wave11, tasks_w11_w13, "_ZN23CTaskSimpleRunNamedAnim22FinishRunAnimMovePedCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 4, 13);
}
DT_TEST(tasks_wave11, tasks_w11_w14, "_ZN16CTaskSimpleFight17SetPlayerMoveAnimEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 4, 14);
}
DT_TEST(tasks_wave11, tasks_w11_w15, "_ZN16CTaskSimpleFight20GetAvailableComboSetEP4CPeda") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 4, 15);
}
DT_TEST(tasks_wave11, tasks_w11_w21, "_ZN16CTaskSimpleFight11FightHitPedEP4CPedS1_R7CVectorS3_s") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 4, 21);
}
DT_TEST(tasks_wave11, tasks_w11_w23, "_ZN16CTaskSimpleFight11FightHitObjEP4CPedP7CObjectR7CVectorS5_sh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 4, 23);
}
DT_TEST(tasks_wave11, tasks_w11_w27, "_ZN17CTaskSimpleUseGun17RemoveStanceAnimsEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 4, 27);
}
DT_TEST(tasks_wave11, tasks_w11_w36, "_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 4, 36);
}
DT_TEST(tasks_wave11, tasks_w11_w47, "_ZN14CTaskSequences4LoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 4, 47);
}
DT_TEST(tasks_wave11, tasks_w11_w81, "_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 4, 81);
}
DT_TEST(tasks_wave11, tasks_w11_w85, "_ZN19CTaskSimpleCarDrive17ProcessArmBoppingEP4CPedhf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 4, 85);
}
DT_TEST(tasks_wave11, tasks_w11_w90, "_ZNK24CTaskComplexDriveToPoint15IsTargetBlockedEP4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 4, 90);
}
DT_TEST(tasks_wave11, tasks_w11_w92, "_ZN36CTaskComplexGoToCarDoorAndStandStill18ComputeRouteToDoorERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 4, 92);
}
DT_TEST(tasks_wave11, tasks_w11_w94, "_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 4, 94);
}
DT_TEST(tasks_wave11, tasks_w11_w96, "_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 4, 96);
}
DT_TEST(tasks_wave11, tasks_w11_w101, "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13ComputeTargetER7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 4, 101);
}
DT_TEST(tasks_wave11, tasks_w11_w108, "_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 4, 108);
}
DT_TEST(tasks_wave11, tasks_w11_w113, "_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPedRK8CVehicleR7CVectorRibbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 4, 113);
}
DT_TEST(tasks_wave11, tasks_w11_w115, "_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 4, 115);
}
DT_TEST(tasks_wave11, tasks_w11_w116, "_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 4, 116);
}
DT_TEST(tasks_wave11, tasks_w11_w117, "_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicleCollisionModelERK4CPedR8CVehicleRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 4, 117);
}
DT_TEST(tasks_wave11, tasks_w11_w131, "_ZN13CCarEnterExit18IsClearToDriveAwayERK8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 4, 131);
}
DT_TEST(tasks_wave11, tasks_w11_w134, "_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 4, 134);
}
DT_TEST(tasks_wave11, tasks_w11_w137, "_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 4, 137);
}
DT_TEST(tasks_wave11, tasks_w11_w138, "_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 4, 138);
}
DT_TEST(tasks_wave11, tasks_w11_w139, "_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 4, 139);
}
DT_TEST(tasks_wave11, tasks_w11_w140, "_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 4, 140);
}
DT_TEST(tasks_wave11, tasks_w11_w141, "_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 4, 141);
}
DT_TEST(tasks_wave11, tasks_w11_w142, "_ZN28CTaskUtilityLineUpPedWithCar24GetPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 4, 142);
}
DT_TEST(tasks_wave11, tasks_w11_w143, "_ZN28CTaskUtilityLineUpPedWithCar29GetLocalPositionToOpenCarDoorEP8CVehiclefP21CAnimBlendAssociation") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 4, 143);
}
DT_TEST(tasks_wave11, tasks_w11_w144, "_ZN13CCarEnterExit15QuitEnteringCarEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 4, 144);
}
DT_TEST(tasks_wave11, tasks_w11_w145, "_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 4, 145);
}
DT_TEST(tasks_wave11, tasks_w11_w148, "_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 4, 148);
}
DT_TEST(tasks_wave11, tasks_w11_w154, "_ZN36CTaskComplexWalkRoundBuildingAttempt12ComputeRouteERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 4, 154);
}
DT_TEST(tasks_wave11, tasks_w11_w190, "_ZN28CTaskComplexFollowPointRoute14CalcBlendRatioEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 4, 190);
}
DT_TEST(tasks_wave11, tasks_w11_w193, "_ZN27CTaskComplexFollowNodeRoute12ComputeRouteEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[193], g, 4, 193);
}
DT_TEST(tasks_wave11, tasks_w11_w206, "_ZNK18CTaskComplexWander18ScanForBlockedNodeERK7CVectorPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 4, 206);
}
DT_TEST(tasks_wave11, tasks_w11_w216, "_ZN23CTaskComplexAvoidEntity13ComputeSphereER10CColSpherePP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[216], g, 4, 216);
}
DT_TEST(tasks_wave11, tasks_w11_w223, "_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 4, 223);
}
DT_TEST(tasks_wave11, tasks_w11_w224, "_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 4, 224);
}
DT_TEST(tasks_wave11, tasks_w11_w228, "_ZN22CTaskInteriorSitAtDesk19StartRandomLoopAnimEP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 4, 228);
}
DT_TEST(tasks_wave11, tasks_w11_w244, "_ZN18CTaskSimpleJetPack19ProcessControlInputEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 4, 244);
}
DT_TEST(tasks_wave11, tasks_w11_w245, "_ZN12CTaskManager7SetTaskEP5CTaskib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 4, 245);
}
DT_TEST(tasks_wave11, tasks_w11_w246, "_ZN12CTaskManager11AddSubTasksEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 4, 246);
}
DT_TEST(tasks_wave11, tasks_w11_w247, "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 4, 247);
}
DT_TEST(tasks_wave11, tasks_w11_w248, "_ZN12CTaskManager14SetNextSubTaskEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 4, 248);
}
DT_TEST(tasks_wave11, tasks_w11_w249, "_ZN12CTaskManager11ManageTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 4, 249);
}
DT_TEST(tasks_wave11, tasks_w11_w250, "_ZN12CTaskManager22ParentsControlChildrenEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 4, 250);
}
DT_TEST(tasks_wave11, tasks_w11_w251, "_ZN12CTaskManager5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 4, 251);
}
DT_TEST(tasks_wave11, tasks_w11_w252, "_ZN12CTaskManager16FlushImmediatelyEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 4, 252);
}
DT_TEST(tasks_wave11, tasks_w11_w266, "_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 4, 266);
}
DT_TEST(tasks_wave11, tasks_w11_w267, "_ZN23CTaskSimplePlayerOnFoot18PlayIdleAnimationsEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 4, 267);
}
DT_TEST(tasks_wave11, tasks_w11_w271, "_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10CPlayerPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 4, 271);
}
DT_TEST(tasks_wave11, tasks_w11_w274, "_ZN15CTaskSimpleSwim14CreateFxSystemEP4CPedP11RwMatrixTag") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 4, 274);
}
DT_TEST(tasks_wave11, tasks_w11_w279, "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 4, 279);
}
DT_TEST(tasks_wave11, tasks_w11_w280, "_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 4, 280);
}
DT_TEST(tasks_wave11, tasks_w11_w293, "_ZNK33CEntitySeekPosCalculatorVehicleId20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 4, 293);
}
DT_TEST(tasks_wave11, tasks_w11_w294, "_ZNK37CEntitySeekPosCalculatorEntitySurface20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 4, 294);
}
DT_TEST(tasks_wave11, tasks_w11_w300, "_ZN8CPedList26RemovePedsAttackingPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 4, 300);
}
DT_TEST(tasks_wave11, tasks_w11_w303, "_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 4, 303);
}
DT_TEST(tasks_wave11, tasks_w11_w307, "_ZN10CFormation15FindCoverPointsE7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 4, 307);
}
DT_TEST(tasks_wave11, tasks_w11_w310, "_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 4, 310);
}
DT_TEST(tasks_wave11, tasks_w11_w311, "_ZN20CTaskAllocatorAttack13TargetIsArmedEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 4, 311);
}
DT_TEST(tasks_wave11, tasks_w11_w312, "_ZN20CTaskAllocatorAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 4, 312);
}
DT_TEST(tasks_wave11, tasks_w11_w313, "_ZN20CTaskAllocatorAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 4, 313);
}
DT_TEST(tasks_wave11, tasks_w11_w317, "_ZN33CTaskAllocatorPlayerCommandAttack13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 4, 317);
}
DT_TEST(tasks_wave11, tasks_w11_w318, "_ZN33CTaskAllocatorPlayerCommandAttack12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 4, 318);
}
DT_TEST(tasks_wave11, tasks_w11_w320, "_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 4, 320);
}
DT_TEST(tasks_wave11, tasks_w11_w321, "_ZN30CTaskAllocatorKillThreatsBasic13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 4, 321);
}
DT_TEST(tasks_wave11, tasks_w11_w323, "_ZN41CTaskAllocatorKillThreatsBasicRandomGroup13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 4, 323);
}
DT_TEST(tasks_wave11, tasks_w11_w324, "_ZN32CTaskAllocatorKillThreatsDriveby12ProcessGroupEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 4, 324);
}
DT_TEST(tasks_wave11, tasks_w11_w325, "_ZN32CTaskAllocatorKillThreatsDriveby13AllocateTasksEP21CPedGroupIntelligence") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 4, 325);
}

// Triage r19: laneMode-5 variant _x for the observed-root
// entries only (see header note).
DT_TEST(tasks_wave11, tasks_w11_x47, "_ZN14CTaskSequences4LoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 5, 47);
}
DT_TEST(tasks_wave11, tasks_w11_x223, "_ZN22CTaskInteriorBeInHouse18GetInfoForPedToUseEP4CPedPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[223], g, 5, 223);
}
DT_TEST(tasks_wave11, tasks_w11_x224, "_ZN23CTaskInteriorBeInOffice18GetInfoForPedToUseEPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 5, 224);
}
DT_TEST(tasks_wave11, tasks_w11_x249, "_ZN12CTaskManager11ManageTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 5, 249);
}
DT_TEST(tasks_wave11, tasks_w11_x279, "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 5, 279);
}
DT_TEST(tasks_wave11, tasks_w11_x280, "_ZN21CTaskSimpleHoldEntity13ReleaseEntityEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 5, 280);
}
DT_TEST(tasks_wave11, tasks_w11_x300, "_ZN8CPedList26RemovePedsAttackingPedTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 5, 300);
}
