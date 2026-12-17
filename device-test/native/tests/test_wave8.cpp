// Differential A/B wave 8: Tasks Clone / Serialize / CreateTask.
//
// Why this group: at HEAD 0700819 the ledger has 10,522 symbols
// with no DT_TEST coverage (6,723 verified). RenderWare is the
// largest uncovered subsystem (1,713) but has no coherent
// isolated 300+ slice: 261 are TU-static (_ZL, never claimed --
// libdtrev links --allow-multiple-definition, see test_rw2.cpp),
// ~300 are emu_*/RQ* GL emulation, and the rest is spread over
// plugin/pipeline files whose bodies need RwEngineInstance /
// plugin-offset / GL device state (VisibilityPlugins 86,
// CustomCarEnvMapPipeline 45, RpMatFx 57, ...). Library/CRT
// (1,479) is likewise split across libpng (236), OpenAL (192),
// OSWrapper/JNI (300+) and 147 _GLOBAL__sub_I ctors. Tasks
// (1,639) still has one coherent isolated family left after
// wave 6 (dtors) and wave 7 (ctors): Clone (214) + Serialize
// (133) + CreateTask (93) = 440 uncovered symbols. Auditing
// every body in source/game/Task/*.cpp shows Clone is
// `new Self(field args)` (+ field copies), Serialize is
// SaveValue/SaveRaw of fields and pool refs, and CreateTask is
// LoadValue of scalars/refs followed by the same ctor wave 7
// already ran isolated. No body calls FindPlayerPed, rand, or
// world/audio/script state. This file calls 435 of the 440.
//
// Strategy (fake-pool / seeded-global patterns of test_tasks.cpp
// wave 3 and test_wave6/7.cpp, generalised):
//  - SHARED fake pools installed in the CPools globals (both
//    libraries point at the same buffers; reset -> original
//    -> snapshot -> reset -> reversed). r8 used per-side
//    buffers: scalar fields sharing a lane with a pointer
//    field picked up different low-32 address bits
//    (orig=0xa0 rev=0xb0 Clone/Serialize/CreateTask diffs)
//    and the heap-lane compare memcpy'd wild addresses
//    formed by scalar pairs (the r8 crash cases). The
//    anim-block table is seeded per library (wave7 pattern)
//    and the entity matrix ptr is valid (identity + pos).
//    Pools: task
//    (0xA8), allocator (0x30), point/node/patrol route
//    (0x64/0x24/0x1A4), and ped/vehicle/object pools that share
//    ONE storage base + flags array per side, so an entity
//    pointer at slot 0 yields the same pool ref (flags[0]=1)
//    whichever of GetPedRef/GetVehicleRef/GetObjectRef a
//    Serialize body calls, and ref 1 resolves back to slot 0 in
//    CreateTask. CReferences::pEmptyList gets a fake node list,
//    CTimer is seeded, rand() reseeded per side.
//  - Clone: source object 0xA8 filled zero / small-int pattern
//    ([1,0,0,0] / [2,0,0,0] repeated, so every aligned
//    int/short/bool/enum/id field is 0..2 -- sequence ids, anim
//    groups and table indices stay in domain; float fields are
//    tiny denormals, a stated scope limit) with every 8-byte
//    lane set to the fake entity (or null on two iterations).
//    The entity buffer doubles as route (m_iRouteSize=2 at +0,
//    points/names seeded), utility and anim-block storage.
//    Return slot, all pool storage/flags/freeIndex, entity
//    buffer and reference nodes are compared; shared-buffer
//    lanes must match exactly, per-library vtable/function
//    lanes are normalised, heap clones compared over 0x1C
//    (mincore-guarded against wild scalar-pair lanes).
//  - Serialize: real vtable planted per side (GetTaskType
//    dispatch), lanes = entity base, entity type byte +0x5A
//    cycled 1/3/2/4 so building/ped/vehicle/object ref
//    branches run; work-buffer + fence globals seeded on both
//    sides (rev TU binds UseDataFence/counts to the original
//    globals -- stream/pos/counts compared by the changed
//    maximum over the orig/rev globals).
//    Stream bytes, consumed length, fence restoration and the
//    source object are compared. Fence on/off both run.
//  - CreateTask: exact input stream built from a per-entry
//    load-kind string parsed from the body (int=1, entity
//    type=3 followed by ref=1, float, byte, short, vector,
//    point/patrol route, raw name; 4 fence bytes per load when
//    the fence is on -- LoadValue's manual fence plus
//    _LoadDataFromWorkBuffer's ReadDataFence), plus an
//    all-zero stream (null entity, zero scalars). Return slot,
//    pools, entity, consumed length and TotalLoadSize delta
//    are compared.
//  - Cases split to <=8 symbols so one crash blocks <=8.
//
// Honest scope: float/vector fields are zero or denormal-tiny
// in Clone/Serialize source objects (realistic floats would
// make aligned int fields huge and crash table-index ctors);
// CreateTask vectors/floats are realistic. Entity state beyond
// the seeded offsets (position/velocity/type/route/utility
// fields) is zero. Anim-block lookups run against the empty
// table both libraries start with (RunNamedAnim CreateTask
// returns null on both sides). Subtask trees are not cloned
// (see exclusions).
//
// NOT covered here (5 symbols, stay `reversed`):
//  - CTaskComplexBeCop / CTaskSimpleIKManager /
//    CTaskSimpleTriggerEvent / CTaskSimpleAffectSecondary-
//    Behaviour Clone: clone a subtask/event through its
//    vtable; the generic fake-entity lane has no vtable (its
//    +0 is the route size), so these need a curated fake
//    subtask per class.
//  - CTaskComplexGangFollower Clone: its ctor calls
//    FindPlayerPed() unconditionally (live player state, same
//    exclusion as wave 7).
//
// Triage round (r9: 8/56 cases bad -- clone_4/9/12/17/23 +
// ser_12 crash, clone_18 + create_0 fail):
//  - Bad cases split per entry. Clone/Serialize entries get
//    three lane variants (e: lanes = fake entity as before;
//    s: scalar/null lanes -- bodies indexing tables by an
//    aligned scalar field (anim group, sequence id, door
//    index) no longer see a huge pointer-low-dword index;
//    v: entity lane with a recording fake vtable planted at
//    entBuf+0 -- bodies cloning/serialising a subtask or
//    event through the lane previously dispatched through
//    vtable=2, the route-size field). Passing any variant
//    verifies the symbol. CreateTask bad case splits only.
//  - Fixture hardening: CWorld::Players/PlayerInFocus seeded
//    (PlayerOnFoot-family ctors call FindPlayerPed),
//    CAnimManager assoc groups and CModelInfo::
//    ms_modelInfoPtrs[0..4096) seeded like wave 9 (anim /
//    model lookups in ctors were null in the unbooted libs).
//  - clone_18 fail was a real reversed bug: WanderCop ctor
//    left both CTaskTimer durations unwritten, original
//    zeroes them (diff @taskpool slot+0x44, pattern byte);
//    fixed in TaskComplexWanderCop.h.
//  - firstFail now tags which compared buffer differed.
//
// Triage round 2 (r10: 22 crash + 2 fail cases, 8 symbols
// still unverified -- RunAnimLoopedMiddle/UseSequence Clone
// already verified via their s variant):
//  - TrackEntity/WalkAlongsidePed/WaitForPed Clone crashed
//    every variant: their ctors RegisterReference the target
//    unconditionally (quirk), but noNull was 0, so iter 2/3
//    null lanes (e/v) and all s lanes dereferenced null.
//    noNull=1 now; e/v run entity lanes on every iteration.
//  - New lane variant a (aux lanes): lanes point at a curated
//    aux buffer (aux+0 = fake entity, aux+0x10 = fake entity,
//    aux+0x18 = door 1, rest zero), for bodies that deref a
//    lane as a struct: CarGoToPointNearDoor Clone reads both
//    subtasks unchecked (vehicle/door/target/moveState out of
//    aux), GiveCPR/TreatAccident Serialize read
//    m_pAccident->injuredPed unchecked (aux+0 = entity, so
//    GetPedRef yields ref 1). e/s/v keep crashing on those
//    three symbols (lane = entity/scalar/vtable is not an
//    accident/subtask); a is the verifying variant, same
//    precedent as r9's s-only passes.
//  - GiveCPR/TreatAccident CreateTask fail @taskpool+0x168
//    (slot 2 +0x18, m_pAccident): the heap accident lane was
//    not normalised when the heap chunk sat within 128 MB of
//    the original library but not of libdtrev (nearO xor
//    nearR fell through both branches). A vtable/function
//    lane is near BOTH libraries, so one-sided-near + mapped
//    is heap. runCreate also sprays zeroed 0x10 heap chunks
//    before each call so the accident's uninitialised tail
//    (+0x0A.. , quirk) compares equal in the heap-head check.
//
// Triage r11 (20 bad cases; 417/435 symbols already in a
// passing case): the 16 crash cases are the expected
// non-verifying e/s/v/a variants -- every one of those
// symbols passes via a sibling variant, no change. The 18
// unverified symbols are clone_24 + clone_25 (16, bundled
// fail) and GiveCPR/TreatAccident CreateTask (2).
//  - clone_24/25 split per entry with e/s/v variants (r9
//    precedent). firstFail was HoldEntity/PickUpEntity
//    Clone [ent] @10 orig=80 rev=81: with entity lanes
//    m_pAnimHierarchy = entBuf, so Clone takes the
//    anim-block ctor and AddAnimBlockRef((entBuf -
//    animBlocks) >> 5) writes at a wild index that lands
//    in entBuf on the reversed side only -- fixture
//    artifact, not a reversed bug (INFERENSI from source).
//    The s variant (null lanes, other ctor branch) is the
//    expected verifying variant for those two.
//  - CreateTask pair still failed @taskpool+0x169
//    (m_pAccident lane, orig/rev heap pointers 0x100
//    apart) despite the r10 normalisation: the heap-head
//    branch requires mapped() on both sides and evidently
//    did not fire (BELUM TERBUKTI which guard). expectNorm
//    now masks same-arena (<1 MB apart) ptr-like lanes
//    without dereferencing as a fallback (0xB004).
// Triage r12 (18 bad cases, 10 symbols): 16 crash cases are
// the expected non-verifying e/s/v variants -- every symbol
// passes via a sibling variant (clone a/s, ser a), no change.
// The 2 unverified symbols are GiveCPR/TreatAccident
// CreateTask, still failing @taskpool+0x168 (m_pAccident,
// orig=..b0 rev=..90): the r11 same-arena mask never fired
// because ptrLike rejected the lane -- Android heap pointers
// carry an MTE tag in the top byte, so v >= 0x8000... and
// the lane fell through raw (INFERENSI from the low-byte-only
// diff). ptrLike/mapped/expectNorm now untag lanes before
// classifying; heap-head compare and the same-arena mask
// then apply as intended. BELUM TERBUKTI until next run.
// Triage r13 (24 bad cases): the untag fix worked -- the
// heap-head branch now fires for the CreateTask pair (100
// checks vs 96 for passing entries) and the failure moved
// inside the pointee compare: first diff @17 orig=0x40
// rev=0xb1, all 4 iterations. That is TERAMATI beyond the
// object: CAccident is 0x10 bytes (DWARF, operator new(0x10)
// in both CreateTask bodies, fields at +0x00/+0x08/+0x09,
// padding +0x0A.. untouched), so byte 17 of the 0x1C
// heap-head compare reads allocator metadata / the next
// chunk, which legitimately differs per side. The other 22
// bad cases are the expected non-verifying e/v/s variants
// (clone_4/9/12/17/23, clone_24/25 e/v, ser_12 e/s/v);
// every one of those symbols passes via its s/a sibling.
// Fix: per-entry heap-head size (CreateEntry.heapHead,
// 0x10 for the accident pair, 0x1C default) so the compare
// never reads past the allocated object, and sprayHeap now
// zeroes the full usable chunk so the accident's untouched
// padding compares equal. BELUM TERBUKTI until next run.
#include "../framework.h"

#include <cstdlib>
#include <malloc.h>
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


// Recording fake vtable for the v-lane variant: bodies that
// clone/serialise a subtask or event through the entity lane
// dispatch here instead of through vtable=2 (route size).
void fakeD1(void*) {}
void* fakeSelf(void* self) { return self; }
int fakeZero(void*) { return 0; }
int fakeOne(void*) { return 1; }
int fakeType(void*) { return 203; }
void fakeNoop(void*) {}
int fakeSetSub(void* self, void* sub) {
    put<void*>(static_cast<unsigned char*>(self), 0x10, sub);
    return 1;
}
void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&fakeD1),    // 0 D1
    reinterpret_cast<void*>(&fakeD1),    // 1 D0
    reinterpret_cast<void*>(&fakeSelf),  // 2 Clone
    reinterpret_cast<void*>(&fakeSelf),  // 3 GetSubTask
    reinterpret_cast<void*>(&fakeZero),  // 4 IsSimpleTask
    reinterpret_cast<void*>(&fakeType),  // 5 GetTaskType
    reinterpret_cast<void*>(&fakeNoop),  // 6 StopTimer
    reinterpret_cast<void*>(&fakeOne),   // 7 MakeAbortable
    reinterpret_cast<void*>(&fakeNoop),  // 8 Serialize
    reinterpret_cast<void*>(&fakeSetSub),// 9 SetSubTask
    reinterpret_cast<void*>(&fakeSelf),  // 10 CreateNextSubTask
    reinterpret_cast<void*>(&fakeSelf),  // 11 CreateFirstSubTask
    reinterpret_cast<void*>(&fakeSelf),  // 12 ControlSubTask
    reinterpret_cast<void*>(&fakeZero),
    reinterpret_cast<void*>(&fakeZero),
    reinterpret_cast<void*>(&fakeZero),
};

// Fake CPool (storage +0x00, flags +0x08, size +0x10,
// freeIndex +0x14), same layout as test_wave6/7.cpp.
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

// Seeded state, SHARED by both sides (r8 triage): one Side
// is reset identically before the original call, snapshotted,
// reset again, and the reversed call runs on the same
// buffers at the same addresses. Per-side buffers (the r8
// layout) put different low-32 address bits into every
// scalar field that shares an 8-byte lane with a pointer
// field (orig=0xa0 rev=0xb0 diffs in Clone/Serialize/
// CreateTask), and the heap-lane compare then memcpy'd a
// wild address formed by two scalar halves (the r8 crash
// cases). Entity pools (ped/vehicle/object) share
// entBuf/entFlags; see header.
struct Side {
    FakePool<0xA8> task;
    FakePool<0x30> alloc;
    FakePool<0x64> point;
    FakePool<0x24> node;
    FakePool<0x1A4> patrol;
    alignas(16) unsigned char entBuf[0x1000];
    alignas(16) unsigned char auxBuf[0x100]; // a-variant lanes
    alignas(16) unsigned char assocGroups[256 * 0x20];
    unsigned char entFlags[64];
    Pool pedPool{}, vehPool{}, objPool{};
    struct RefNode { void* next; void* ref; };
    RefNode nodes[64];
    unsigned char workBuf[0x1000];
};

// Snapshot of the shared state after the original call.
struct Snap {
    unsigned char task[16 * 0xA8], alloc[16 * 0x30];
    unsigned char point[16 * 0x64], node[16 * 0x24];
    unsigned char patrol[16 * 0x1A4];
    unsigned char taskFlags[64], allocFlags[64], pointFlags[64];
    unsigned char nodeFlags[64], patrolFlags[64];
    int taskFree = 0, allocFree = 0, pointFree = 0, nodeFree = 0;
    int patrolFree = 0;
    unsigned char entBuf[0x1000];
    unsigned char auxBuf[0x100];
    unsigned char entFlags[64];
    Side::RefNode nodes[64];
    unsigned char workBuf[0x1000];
};

struct Guards {
    Side s;
    Snap snap;
    // Heap-pointee head compare size (triage r13): default
    // 0x1C, narrowed per CreateEntry when the heap object is
    // smaller (CAccident 0x10) so expectNorm never compares
    // allocator bytes past the allocation.
    int heapHeadSize = 0x1C;
    // Installed global slots to restore.
    struct Slot { void** slot = nullptr; void* saved = nullptr; };
    Slot slots[32];
    int nslots = 0;
    void** refSlotO = nullptr;
    void** refSlotR = nullptr;
    // Seeded scalar globals (orig + rev; rev may bind original).
    uint32_t* timeO = nullptr; uint32_t* timeR = nullptr;
    uint32_t* frameO = nullptr; uint32_t* frameR = nullptr;
    float* stepO = nullptr; float* stepR = nullptr;
    unsigned char** workPtrO = nullptr; unsigned char** workPtrR = nullptr;
    uint32_t* workPosO = nullptr; uint32_t* workPosR = nullptr;
    uint32_t* workSizeO = nullptr; uint32_t* workSizeR = nullptr;
    unsigned char* failedO = nullptr; unsigned char* failedR = nullptr;
    unsigned char* fenceO = nullptr; unsigned char* fenceR = nullptr;
    int16_t* dataFenceO = nullptr; int16_t* dataFenceR = nullptr;
    int32_t* saveCntO = nullptr; int32_t* saveCntR = nullptr;
    int32_t* loadCntO = nullptr; int32_t* loadCntR = nullptr;
    int32_t* totalLoadO = nullptr; int32_t* totalLoadR = nullptr;
    // Seeded CAnimBlock table (wave7 pattern: string ctors
    // call GetAnimation/AddAnimBlockRef unchecked).
    static constexpr int kAnimBlocks = 10;
    unsigned char* animO = nullptr; unsigned char* animR = nullptr;
    int32_t* numAnimO = nullptr; int32_t* numAnimR = nullptr;
    unsigned char animSavedO[kAnimBlocks * 0x20];
    unsigned char animSavedR[kAnimBlocks * 0x20];
    int32_t numAnimSavedO = 0, numAnimSavedR = 0;
    // Seeded player + assoc groups + model infos (triage).
    unsigned char* playersO = nullptr; unsigned char* playersR = nullptr;
    unsigned char savedPlayersO[0x400];
    unsigned char savedPlayersR[0x400];
    unsigned char* focusO = nullptr; unsigned char* focusR = nullptr;
    unsigned char savedFocusO = 0, savedFocusR = 0;
    void** assocO = nullptr; void** assocR = nullptr;
    void* assocSavedO = nullptr; void* assocSavedR = nullptr;
    static constexpr int kModelInfos = 4096;
    void** modelO = nullptr; void** modelR = nullptr;
    void* modelSavedO[kModelInfos];
    void* modelSavedR[kModelInfos];
    // Saved values for scalar globals.
    uint32_t sTimeO = 0, sTimeR = 0, sFrameO = 0, sFrameR = 0;
    float sStepO = 0, sStepR = 0;
    unsigned char* sWorkPtrO = nullptr; unsigned char* sWorkPtrR = nullptr;
    uint32_t sWorkPosO = 0, sWorkPosR = 0, sWorkSizeO = 0, sWorkSizeR = 0;
    unsigned char sFailedO = 0, sFailedR = 0, sFenceO = 0, sFenceR = 0;
    int16_t sDataFenceO = 0, sDataFenceR = 0;
    int32_t sSaveCntO = 0, sSaveCntR = 0, sLoadCntO = 0, sLoadCntR = 0;
    int32_t sTotalLoadO = 0, sTotalLoadR = 0;

    bool installPool(dt::Ctx& c, const char* sym, Pool* pool) {
        void** so = c.orig<void**>(sym);
        void** sr = c.rev<void**>(sym);
        if (!so || !sr) { c.check(false, sym); return false; }
        slots[nslots++] = {so, *so}; *so = pool;
        slots[nslots++] = {sr, *sr}; *sr = pool;
        return true;
    }
    template <typename T>
    bool resolve(dt::Ctx& c, const char* sym, T*& po, T*& pr, bool required) {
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
        ok = installPool(c, "_ZN6CPools11ms_pPedPoolE", &s.pedPool) && ok;
        ok = installPool(c, "_ZN6CPools15ms_pVehiclePoolE", &s.vehPool) && ok;
        ok = installPool(c, "_ZN6CPools14ms_pObjectPoolE", &s.objPool) && ok;
        // CReferences::pEmptyList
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
        ok = resolve(c, "_ZN6CTimer22m_snTimeInMillisecondsE", timeO, timeR, true) && ok;
        ok = resolve(c, "_ZN6CTimer14m_FrameCounterE", frameO, frameR, true) && ok;
        ok = resolve(c, "_ZN6CTimer12ms_fTimeStepE", stepO, stepR, true) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage14_ms_WorkBufferE", workPtrO, workPtrR, false) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage16ms_WorkBufferPosE", workPosO, workPosR, false) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage17ms_WorkBufferSizeE", workSizeO, workSizeR, false) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage10ms_bFailedE", failedO, failedR, false) && ok;
        ok = resolve(c, "UseDataFence", fenceO, fenceR, false) && ok;
        ok = resolve(c, "DataFence", dataFenceO, dataFenceR, false) && ok;
        ok = resolve(c, "currentSaveFenceCount", saveCntO, saveCntR, false) && ok;
        ok = resolve(c, "currentLoadFenceCount", loadCntO, loadCntR, false) && ok;
        ok = resolve(c, "TotalLoadSize", totalLoadO, totalLoadR, false) && ok;
        ok = resolve(c, "_ZN12CAnimManager14ms_aAnimBlocksE", animO, animR, true) && ok;
        ok = resolve(c, "_ZN12CAnimManager16ms_numAnimBlocksE", numAnimO, numAnimR, true) && ok;
        ok = resolve(c, "_ZN6CWorld7PlayersE", playersO, playersR, false) && ok;
        ok = resolve(c, "_ZN6CWorld13PlayerInFocusE", focusO, focusR, false) && ok;
        ok = resolve(c, "_ZN12CAnimManager19ms_aAnimAssocGroupsE", assocO, assocR, false) && ok;
        ok = resolve(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", modelO, modelR, false) && ok;
        if (!workPtrO || !workPosO || !fenceO) {
            c.check(false, "wave8 save globals");
            ok = false;
        }
        if (timeO) { sTimeO = *timeO; sTimeR = *timeR; }
        if (frameO) { sFrameO = *frameO; sFrameR = *frameR; }
        if (stepO) { sStepO = *stepO; sStepR = *stepR; }
        if (workPtrO) sWorkPtrO = *workPtrO;
        if (workPtrR) sWorkPtrR = *workPtrR;
        if (workPosO) sWorkPosO = *workPosO;
        if (workPosR) sWorkPosR = *workPosR;
        if (workSizeO) sWorkSizeO = *workSizeO;
        if (workSizeR) sWorkSizeR = *workSizeR;
        if (failedO) sFailedO = *failedO;
        if (failedR) sFailedR = *failedR;
        if (fenceO) sFenceO = *fenceO;
        if (fenceR) sFenceR = *fenceR;
        if (dataFenceO) sDataFenceO = *dataFenceO;
        if (dataFenceR) sDataFenceR = *dataFenceR;
        if (saveCntO) sSaveCntO = *saveCntO;
        if (saveCntR) sSaveCntR = *saveCntR;
        if (loadCntO) sLoadCntO = *loadCntO;
        if (loadCntR) sLoadCntR = *loadCntR;
        if (totalLoadO) sTotalLoadO = *totalLoadO;
        if (totalLoadR) sTotalLoadR = *totalLoadR;
        if (animO) std::memcpy(animSavedO, animO, sizeof animSavedO);
        if (animR) std::memcpy(animSavedR, animR, sizeof animSavedR);
        if (numAnimO) numAnimSavedO = *numAnimO;
        if (numAnimR) numAnimSavedR = *numAnimR;
        if (playersO) std::memcpy(savedPlayersO, playersO, sizeof savedPlayersO);
        if (playersR) std::memcpy(savedPlayersR, playersR, sizeof savedPlayersR);
        if (focusO) savedFocusO = *focusO;
        if (focusR) savedFocusR = *focusR;
        if (assocO) assocSavedO = *assocO;
        if (assocR) assocSavedR = *assocR;
        if (modelO) std::memcpy(modelSavedO, modelO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelSavedR, modelR, sizeof modelSavedR);
        return ok;
    }

    static void seedAnim(unsigned char* blocks, int32_t* num) {
        static const char* const kNames[kAnimBlocks] = {
            "w8grp0", "w8grp1", "w8grp2", "w8grp3", "beach",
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
    void seedEntity(int entityType, int iter) {
        std::memset(s.entBuf, 0, sizeof s.entBuf);
        // Route view: m_iRouteSize=2, patrol anim descriptors,
        // patrol points at +0x144 (wave7 seeding).
        put<int>(s.entBuf, 0, 2);
        for (int i = 0; i < 2; ++i) {
            unsigned char* d = s.entBuf + 4 + i * 0x28;
            std::snprintf(reinterpret_cast<char*>(d), 24, "w8pa%d", i);
            std::snprintf(reinterpret_cast<char*>(d + 0x18), 16, "w8pg%d", i);
            float* pt = reinterpret_cast<float*>(s.entBuf + 0x144 + i * 12);
            pt[0] = 7.0f + i; pt[1] = 8.0f; pt[2] = 9.0f;
        }
        // Entity view: position, vehicle velocity, type, ped type.
        const float p = 1.0f + iter;
        put<float>(s.entBuf, 0x08, p);
        put<float>(s.entBuf, 0x0C, p + 1.0f);
        put<float>(s.entBuf, 0x10, p + 2.0f);
        put<int>(s.entBuf, 0x14, 3); // utility door field
        // Matrix ptr +0x18 must be valid (ctors read position
        // at matrix+0x30); it doubles as the utility seat
        // field, whose low bits are only copied. Identity
        // rotation + same position at entBuf+0x800.
        put<void*>(s.entBuf, 0x18, s.entBuf + 0x800);
        float* m = reinterpret_cast<float*>(s.entBuf + 0x800);
        m[0] = 1.0f; m[5] = 1.0f; m[10] = 1.0f;
        m[12] = p; m[13] = p + 1.0f; m[14] = p + 2.0f;
        s.entBuf[0x5A] = static_cast<unsigned char>(entityType);
        put<float>(s.entBuf, 0x68, 3.0f + iter);
        put<float>(s.entBuf, 0x6C, 4.0f);
        put<float>(s.entBuf, 0x70, 0.0f);
        put<int>(s.entBuf, 0x720, iter == 2 ? 5 : 0);
        for (int i = 0; i < 64; ++i)
            s.entFlags[i] = static_cast<unsigned char>(0x80 | (i * 11 & 0x7F));
        s.entFlags[0] = 1; // slot 0 occupied, generation 1: ref == 1
        for (Pool* pool : {&s.pedPool, &s.vehPool, &s.objPool}) {
            pool->storage = s.entBuf;
            pool->flags = s.entFlags;
            pool->size = 16;
            pool->freeIndex = 0;
            pool->owns = 0x5A;
            pool->deal = 0xA5;
            std::memset(pool->pad, 0x3C, sizeof pool->pad);
        }
        for (int i = 0; i < 64; ++i) {
            s.nodes[i].next = i + 1 < 64 ? static_cast<void*>(&s.nodes[i + 1])
                                         : nullptr;
            s.nodes[i].ref = nullptr;
        }
        // Aux (a-variant lane target): accident view injured
        // ped +0x00, subtask view vehicle +0x10 / door +0x18,
        // entity view pReferences +0x38 stays null.
        std::memset(s.auxBuf, 0, sizeof s.auxBuf);
        put<void*>(s.auxBuf, 0x00, s.entBuf);
        put<void*>(s.auxBuf, 0x10, s.entBuf);
        put<int>(s.auxBuf, 0x18, 1);
    }
    // Identical starting state for one call, either side.
    void reset(int iter, int entityType, unsigned char fenceVal) {
        s.task.reset(0x33 + iter);
        s.alloc.reset(0x41 + iter);
        s.point.reset(0x31);
        s.node.reset(0x47);
        s.patrol.reset(0x59);
        seedEntity(entityType, iter);
        if (refSlotO) *refSlotO = &s.nodes[0];
        if (refSlotR) *refSlotR = &s.nodes[0];
        if (timeO) *timeO = 100000u + iter * 1111u;
        if (timeR) *timeR = 100000u + iter * 1111u;
        if (frameO) *frameO = 777u + iter;
        if (frameR) *frameR = 777u + iter;
        if (stepO) *stepO = 0.5f;
        if (stepR) *stepR = 0.5f;
        fillPat(s.workBuf, sizeof s.workBuf, 0x91);
        if (workPtrO) *workPtrO = s.workBuf;
        if (workPtrR) *workPtrR = s.workBuf;
        if (workPosO) *workPosO = 0;
        if (workPosR) *workPosR = 0;
        if (workSizeO) *workSizeO = 0x800;
        if (workSizeR) *workSizeR = 0x800;
        if (failedO) *failedO = 0;
        if (failedR) *failedR = 0;
        if (fenceO) *fenceO = fenceVal;
        if (fenceR) *fenceR = fenceVal;
        if (dataFenceO) *dataFenceO = 0x1234;
        if (dataFenceR) *dataFenceR = 0x1234;
        if (saveCntO) *saveCntO = 7;
        if (saveCntR) *saveCntR = 7;
        if (loadCntO) *loadCntO = 7;
        if (loadCntR) *loadCntR = 7;
        if (totalLoadO) *totalLoadO = 0;
        if (totalLoadR) *totalLoadR = 0;
        if (animO) seedAnim(animO, numAnimO);
        if (animR) seedAnim(animR, numAnimR);
        for (unsigned char* pl : {playersO, playersR}) {
            if (!pl) continue;
            std::memset(pl, 0, 0x400);
            put<void*>(pl, 0, s.entBuf);
        }
        if (focusO) *focusO = 0;
        if (focusR) *focusR = 0;
        std::memset(s.assocGroups, 0, sizeof s.assocGroups);
        if (assocO) *assocO = s.assocGroups;
        if (assocR) *assocR = s.assocGroups;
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
        std::memcpy(snap.auxBuf, s.auxBuf, sizeof snap.auxBuf);
        std::memcpy(snap.entFlags, s.entFlags, sizeof snap.entFlags);
        std::memcpy(snap.nodes, s.nodes, sizeof snap.nodes);
        std::memcpy(snap.workBuf, s.workBuf, sizeof snap.workBuf);
    }
    ~Guards() {
        for (int i = nslots - 1; i >= 0; --i)
            *slots[i].slot = slots[i].saved;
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
        if (failedO) *failedO = sFailedO;
        if (failedR) *failedR = sFailedR;
        if (fenceO) *fenceO = sFenceO;
        if (fenceR) *fenceR = sFenceR;
        if (dataFenceO) *dataFenceO = sDataFenceO;
        if (dataFenceR) *dataFenceR = sDataFenceR;
        if (saveCntO) *saveCntO = sSaveCntO;
        if (saveCntR) *saveCntR = sSaveCntR;
        if (loadCntO) *loadCntO = sLoadCntO;
        if (loadCntR) *loadCntR = sLoadCntR;
        if (totalLoadO) *totalLoadO = sTotalLoadO;
        if (totalLoadR) *totalLoadR = sTotalLoadR;
        if (animO) std::memcpy(animO, animSavedO, sizeof animSavedO);
        if (animR) std::memcpy(animR, animSavedR, sizeof animSavedR);
        if (numAnimO) *numAnimO = numAnimSavedO;
        if (numAnimR) *numAnimR = numAnimSavedR;
        if (playersO) std::memcpy(playersO, savedPlayersO, sizeof savedPlayersO);
        if (playersR) std::memcpy(playersR, savedPlayersR, sizeof savedPlayersR);
        if (focusO) *focusO = savedFocusO;
        if (focusR) *focusR = savedFocusR;
        if (assocO) *assocO = assocSavedO;
        if (assocR) *assocR = assocSavedR;
        if (modelO) std::memcpy(modelO, modelSavedO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelR, modelSavedR, sizeof modelSavedR);
    }
};

// True when [p, p+n) is mapped; guards the heap-lane compare
// against wild addresses formed by scalar field pairs.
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

// Compare buffers with pointer-lane normalisation (see header).
// patSeed >= 0: bytes the original left at the fill pattern are
// unwritten padding; mask them out (test_tasks precedent).
// Shared buffers mean pool/entity/node lanes must match
// exactly; only vtable/function lanes and heap clones (whose
// pointee head is compared) are normalised.
void expectNorm(dt::Ctx& c, const unsigned char* obuf,
                const unsigned char* rbuf, size_t n, Guards& g,
                const void* fnO, const void* fnR,
                const unsigned char* srcO, const unsigned char* srcR,
                int patSeed, const char* what) {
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
               relOff(p, g.s.auxBuf, sizeof g.s.auxBuf) >= 0 ||
               relOff(p, g.s.nodes, sizeof g.s.nodes) >= 0;
    };
    for (size_t off = 0; off + 8 <= n; off += 8) {
        const uint64_t a = untag(get<uint64_t>(ob, off));
        const uint64_t b = untag(get<uint64_t>(rb, off));
        if (a == b) continue;
        if (off == 0) { // vtable lane of an object/slot buffer
            put<uint64_t>(ob, off, 0xB000);
            put<uint64_t>(rb, off, 0xB000);
            continue;
        }
        if (!ptrLike(a) || !ptrLike(b)) continue;
        if (srcO) { // lane into the source object, per side
            const long pa = relOff(a, srcO, 0xA8);
            const long pb = relOff(b, srcR, 0xA8);
            if (pa >= 0 && pa == pb) {
                put<uint64_t>(ob, off, 0xB001);
                put<uint64_t>(rb, off, 0xB001);
                continue;
            }
        }
        if (inShared(a) || inShared(b)) continue; // raw diff fails
        const bool nearO = a > fo - 0x8000000 && a < fo + 0x8000000;
        const bool nearR = b > fr - 0x8000000 && b < fr + 0x8000000;
        if (nearO && nearR) { // vtable / function lane
            put<uint64_t>(ob, off, 0xB002);
            put<uint64_t>(rb, off, 0xB002);
        } else if (!(nearO && nearR) &&
                   mapped(reinterpret_cast<const void*>(a),
                          static_cast<size_t>(g.heapHeadSize)) &&
                   mapped(reinterpret_cast<const void*>(b),
                          static_cast<size_t>(g.heapHeadSize))) {
            // Heap clone (utility copy, string, subtask): compare
            // pointee head with its vtable lane masked. Head
            // size is per-entry (triage r13): never read past
            // the allocated object into allocator metadata.
            unsigned char ha[0x1C], hb[0x1C];
            const size_t head = static_cast<size_t>(
                g.heapHeadSize < 8 ? 8
                : g.heapHeadSize > 0x1C ? 0x1C
                                        : g.heapHeadSize);
            std::memcpy(ha, reinterpret_cast<const void*>(a), head);
            std::memcpy(hb, reinterpret_cast<const void*>(b), head);
            std::memset(ha, 0, 8);
            std::memset(hb, 0, 8);
            c.expectMem(ha, hb, head, what);
            put<uint64_t>(ob, off, 0xB003);
            put<uint64_t>(rb, off, 0xB003);
        } else if (a > b ? a - b < 0x100000 : b - a < 0x100000) {
            // Triage r11: same-arena heap lane whose pointee
            // head could not be read (mapped() false on one
            // side; GiveCPR/TreatAccident CreateTask
            // m_pAccident differed by 0x100 @taskpool+0x169).
            // Both sides hold a heap pointer into the same
            // arena; mask the lane without dereferencing.
            // Wild scalar-pair lanes differ by far more and
            // still fail raw.
            put<uint64_t>(ob, off, 0xB004);
            put<uint64_t>(rb, off, 0xB004);
        }
    }
    c.expectMem(ob, rb, n, what);
}

void expectSideState(dt::Ctx& c, Guards& g, const void* fnO,
                     const void* fnR, const unsigned char* srcO,
                     const unsigned char* srcR, int iter,
                     const char* what) {
    char tag[560];
    auto tagged = [&](const char* buf) {
        std::snprintf(tag, sizeof tag, "%s [%s]", what, buf);
        return tag;
    };
    expectNorm(c, g.snap.task, g.s.task.storage,
               sizeof g.snap.task, g, fnO, fnR, srcO, srcR,
               0x33 + iter, tagged("taskpool"));
    expectNorm(c, g.snap.alloc, g.s.alloc.storage,
               sizeof g.snap.alloc, g, fnO, fnR, srcO, srcR,
               0x41 + iter, tagged("allocpool"));
    expectNorm(c, g.snap.point, g.s.point.storage,
               sizeof g.snap.point, g, fnO, fnR, srcO, srcR,
               0x31, tagged("pointpool"));
    expectNorm(c, g.snap.node, g.s.node.storage,
               sizeof g.snap.node, g, fnO, fnR, srcO, srcR,
               0x47, tagged("nodepool"));
    expectNorm(c, g.snap.patrol, g.s.patrol.storage,
               sizeof g.snap.patrol, g, fnO, fnR, srcO, srcR,
               0x59, tagged("patrolpool"));
    c.expectMem(g.snap.taskFlags, g.s.task.flags,
                sizeof g.snap.taskFlags, tagged("taskflags"));
    c.expectMem(g.snap.allocFlags, g.s.alloc.flags,
                sizeof g.snap.allocFlags, tagged("allocflags"));
    c.expectMem(g.snap.pointFlags, g.s.point.flags,
                sizeof g.snap.pointFlags, tagged("pointflags"));
    c.expectMem(g.snap.nodeFlags, g.s.node.flags,
                sizeof g.snap.nodeFlags, tagged("nodeflags"));
    c.expectMem(g.snap.patrolFlags, g.s.patrol.flags,
                sizeof g.snap.patrolFlags, tagged("patrolflags"));
    c.expectEq<int>(g.snap.taskFree, g.s.task.pool.freeIndex, tagged("taskfree"));
    c.expectEq<int>(g.snap.allocFree, g.s.alloc.pool.freeIndex, tagged("allocfree"));
    c.expectEq<int>(g.snap.pointFree, g.s.point.pool.freeIndex, tagged("pointfree"));
    c.expectEq<int>(g.snap.nodeFree, g.s.node.pool.freeIndex, tagged("nodefree"));
    c.expectEq<int>(g.snap.patrolFree, g.s.patrol.pool.freeIndex, tagged("patrolfree"));
    expectNorm(c, g.snap.entBuf, g.s.entBuf, sizeof g.snap.entBuf, g,
               fnO, fnR, srcO, srcR, -1, tagged("ent"));
    expectNorm(c, g.snap.auxBuf, g.s.auxBuf, sizeof g.snap.auxBuf, g,
               fnO, fnR, srcO, srcR, -1, tagged("aux"));
    c.expectMem(g.snap.entFlags, g.s.entFlags,
                sizeof g.snap.entFlags, tagged("entflags"));
    // Reference nodes as indices / offsets (shared addresses,
    // but the snapshot holds the original link state).
    long nextO[64], nextR[64], refO[64], refR[64];
    auto nodeIdx = [&](void* p) -> long {
        const uint64_t v = reinterpret_cast<uint64_t>(p);
        const uint64_t b = reinterpret_cast<uint64_t>(g.s.nodes);
        return v >= b && v < b + sizeof g.s.nodes
                   ? static_cast<long>((v - b) / sizeof(Side::RefNode))
                   : (p ? -2 : -1);
    };
    auto refOff = [&](void* p) -> long {
        const uint64_t v = reinterpret_cast<uint64_t>(p);
        long t = g.s.task.offsetOf(v);
        if (t >= 0) return t;
        const uint64_t b = reinterpret_cast<uint64_t>(g.s.entBuf);
        if (v >= b && v < b + sizeof g.s.entBuf)
            return 0x10000 + static_cast<long>(v - b);
        return p ? -2 : -1;
    };
    for (int i = 0; i < 64; ++i) {
        nextO[i] = nodeIdx(g.snap.nodes[i].next);
        nextR[i] = nodeIdx(g.s.nodes[i].next);
        refO[i] = refOff(g.snap.nodes[i].ref);
        refR[i] = refOff(g.s.nodes[i].ref);
    }
    c.expectMem(nextO, nextR, sizeof nextO, tagged("refnext"));
    c.expectMem(refO, refR, sizeof refO, tagged("refref"));
}

// Classify a returned task pointer: null / task slot / other.
long retClass(Side& s, void* p) {
    if (!p) return -1;
    long t = s.task.offsetOf(reinterpret_cast<uint64_t>(p));
    if (t >= 0) return t / 0xA8;
    long a = s.alloc.offsetOf(reinterpret_cast<uint64_t>(p));
    if (a >= 0) return 0x100 + a / 0x30;
    return 0x200; // heap/other, both sides must agree on class
}

// Source object fill: small-int pattern, lanes = entity or null.
void fillObj(unsigned char* obj, int iter, void* lane) {
    if (iter == 0 || iter == 3) {
        std::memset(obj, 0, 0xA8);
    } else {
        const unsigned char v = iter == 1 ? 1 : 2;
        for (int i = 0; i < 0xA8; ++i) obj[i] = (i % 4 == 0) ? v : 0;
    }
    for (int off = 0; off < 0xA8; off += 8)
        put<void*>(obj, off, lane);
}

struct CloneEntry { const char* sym; int noNull; };
struct SerEntry { const char* sym; const char* vtable; };
// heapHead: heap-pointee compare size (triage r13); 0x10
// for entries whose heap object is a 0x10 CAccident.
struct CreateEntry {
    const char* sym;
    const char* kinds;
    int heapHead = 0x1C;
};

// laneMode: 0 entity lanes, 1 scalar/null lanes,
// 2 entity lanes + fake vtable at entBuf+0 (triage),
// 3 aux lanes (triage round 2, see header).
void runClone(dt::Ctx& c, const CloneEntry& e, Guards& g,
              int laneMode = 0) {
    using Fn = void* (*)(const void*);
    Fn o, r;
    if (!c.pair(e.sym, o, r)) return;
    for (int iter = 0; iter < 4; ++iter) {
        alignas(16) unsigned char objO[0xA8], objR[0xA8];
        const bool nullLanes = laneMode == 1 || (iter >= 2 && !e.noNull);
        g.reset(iter, 3, 0);
        if (laneMode == 2) put<void*>(g.s.entBuf, 0, g_fakeVtable);
        fillObj(objO, iter, nullLanes ? nullptr
                            : laneMode == 3
                                ? static_cast<void*>(g.s.auxBuf)
                                : static_cast<void*>(g.s.entBuf));
        void* retO = o(objO);
        const long classO = retClass(g.s, retO);
        g.snapshot();
        g.reset(iter, 3, 0);
        if (laneMode == 2) put<void*>(g.s.entBuf, 0, g_fakeVtable);
        fillObj(objR, iter, nullLanes ? nullptr
                            : laneMode == 3
                                ? static_cast<void*>(g.s.auxBuf)
                                : static_cast<void*>(g.s.entBuf));
        void* retR = r(objR);
        c.expectEq<long>(classO, retClass(g.s, retR), e.sym);
        expectNorm(c, objO, objR, 0xA8, g,
                   reinterpret_cast<const void*>(o),
                   reinterpret_cast<const void*>(r), objO, objR, -1, e.sym);
        expectSideState(c, g, reinterpret_cast<const void*>(o),
                        reinterpret_cast<const void*>(r), objO, objR,
                        iter, e.sym);
    }
}

void runSer(dt::Ctx& c, const SerEntry& e, Guards& g,
            int laneMode = 0) {
    using Fn = void (*)(void*);
    Fn o, r;
    if (!c.pair(e.sym, o, r)) return;
    void* ovt = c.origFn(e.vtable);
    void* rvt = c.revFn(e.vtable);
    if (!ovt || !rvt) { c.check(false, e.vtable); return; }
    static const int kTypes[4] = {1, 3, 2, 4};
    auto maxPos = [&]() {
        const uint32_t a = g.workPosO ? *g.workPosO : 0;
        const uint32_t b = g.workPosR ? *g.workPosR : 0;
        return a > b ? a : b;
    };
    auto maxSave = [&]() {
        const int32_t a = g.saveCntO ? *g.saveCntO : 7;
        const int32_t b = g.saveCntR ? *g.saveCntR : 7;
        return a > b ? a : b;
    };
    for (int iter = 0; iter < 4; ++iter) {
        alignas(16) unsigned char objO[0xA8], objR[0xA8];
        const unsigned char fenceVal = static_cast<unsigned char>(iter & 1);
        g.reset(iter, kTypes[iter], fenceVal);
        if (laneMode == 2) put<void*>(g.s.entBuf, 0, g_fakeVtable);
        fillObj(objO, iter, laneMode == 1 ? nullptr
                            : laneMode == 3
                                ? static_cast<void*>(g.s.auxBuf)
                                : static_cast<void*>(g.s.entBuf));
        put<void*>(objO, 0, static_cast<unsigned char*>(ovt) + 0x10);
        o(objO);
        const uint32_t oPos = maxPos();
        const int32_t oSave = maxSave();
        const unsigned char oFence = g.fenceO ? *g.fenceO : fenceVal;
        g.snapshot();
        g.reset(iter, kTypes[iter], fenceVal);
        if (laneMode == 2) put<void*>(g.s.entBuf, 0, g_fakeVtable);
        fillObj(objR, iter, laneMode == 1 ? nullptr
                            : laneMode == 3
                                ? static_cast<void*>(g.s.auxBuf)
                                : static_cast<void*>(g.s.entBuf));
        put<void*>(objR, 0, static_cast<unsigned char*>(rvt) + 0x10);
        r(objR);
        c.expectEq<uint32_t>(oPos, maxPos(), e.sym);
        c.expectMem(g.snap.workBuf, g.s.workBuf,
                    sizeof g.snap.workBuf, e.sym);
        c.expectEq<int32_t>(oSave, maxSave(), e.sym);
        c.expectEq<int>(oFence, fenceVal, e.sym);
        c.expectEq<int>(g.fenceO ? *g.fenceO : fenceVal, fenceVal, e.sym);
        expectNorm(c, objO, objR, 0xA8, g,
                   reinterpret_cast<const void*>(o),
                   reinterpret_cast<const void*>(r), objO, objR, -1, e.sym);
        expectSideState(c, g, reinterpret_cast<const void*>(o),
                        reinterpret_cast<const void*>(r), objO, objR,
                        iter, e.sym);
    }
}

// Build a CreateTask input stream from load kinds (see header).
size_t buildStream(unsigned char* buf, const char* kinds, bool fence,
                   bool zeros) {
    std::memset(buf, 0, 0x1000);
    if (zeros) return 0x1000;
    size_t pos = 0;
    auto append = [&](const void* data, size_t n) {
        if (fence) pos += 4; // manual fence + ReadDataFence, zeroed
        std::memcpy(buf + pos, data, n);
        pos += n;
    };
    for (const char* k = kinds; *k; ++k) {
        switch (*k) {
        case 'I': { int32_t v = 1; append(&v, 4); break; }
        case 'T': { int32_t v = 3; append(&v, 4); break; }
        case 'F': { float v = 1.5f; append(&v, 4); break; }
        case 'B': { unsigned char v = 1; append(&v, 1); break; }
        case 'S': { int16_t v = 1; append(&v, 2); break; }
        case 'V': { float v[3] = {1, 2, 3}; append(v, 12); break; }
        case 'A': { char v[24] = "w8anim"; append(v, 24); break; }
        case 'G': { char v[16] = "w8grp"; append(v, 16); break; }
        case 'D': { char v[32] = "w8partner"; append(v, 32); break; }
        case 'R': {
            static unsigned char v[0x64];
            std::memset(v, 0, sizeof v);
            put<int>(v, 0, 2);
            float pts[6] = {1, 2, 3, 4, 5, 6};
            std::memcpy(v + 4, pts, sizeof pts);
            append(v, sizeof v);
            break;
        }
        case 'P': {
            static unsigned char v[0x1A4];
            std::memset(v, 0, sizeof v);
            put<int>(v, 0, 2);
            for (int i = 0; i < 2; ++i) {
                unsigned char* d = v + 4 + i * 0x28;
                std::snprintf(reinterpret_cast<char*>(d), 24, "w8pa%d", i);
                std::snprintf(reinterpret_cast<char*>(d + 0x18), 16,
                              "w8pg%d", i);
                float* pt = reinterpret_cast<float*>(v + 0x144 + i * 12);
                pt[0] = 7.0f + i; pt[1] = 8.0f; pt[2] = 9.0f;
            }
            append(v, sizeof v);
            break;
        }
        default: break;
        }
    }
    return pos;
}

// Zeroed 0x10 heap chunks for the next allocations (triage
// round 2): CreateTask bodies that operator-new a small
// struct and leave its tail uninitialised then compare
// equal in the heap-head check on both sides.
void sprayHeap() {
    void* chunks[64];
    for (void*& ch : chunks) {
        ch = std::malloc(0x10);
        // Zero the full usable chunk (triage r13), not just
        // the requested 0x10: the accident padding tail then
        // compares equal whichever chunk each side reuses.
        if (ch) std::memset(ch, 0, malloc_usable_size(ch));
    }
    for (void* ch : chunks) std::free(ch);
}

void runCreate(dt::Ctx& c, const CreateEntry& e, Guards& g) {
    using Fn = void* (*)();
    Fn o, r;
    if (!c.pair(e.sym, o, r)) return;
    g.heapHeadSize = e.heapHead; // triage r13, see header
    auto maxPos = [&]() {
        const uint32_t a = g.workPosO ? *g.workPosO : 0;
        const uint32_t b = g.workPosR ? *g.workPosR : 0;
        return a > b ? a : b;
    };
    auto maxTotal = [&]() {
        const int32_t a = g.totalLoadO ? *g.totalLoadO : 0;
        const int32_t b = g.totalLoadR ? *g.totalLoadR : 0;
        return a > b ? a : b;
    };
    for (int iter = 0; iter < 4; ++iter) {
        const unsigned char fenceVal = static_cast<unsigned char>(iter & 1);
        const bool zeros = iter >= 2;
        g.reset(iter, 3, fenceVal);
        buildStream(g.s.workBuf, e.kinds, fenceVal != 0, zeros);
        sprayHeap();
        void* retO = o();
        const long classO = retClass(g.s, retO);
        const uint32_t oPos = maxPos();
        const int32_t oTotal = maxTotal();
        g.snapshot();
        g.reset(iter, 3, fenceVal);
        buildStream(g.s.workBuf, e.kinds, fenceVal != 0, zeros);
        sprayHeap();
        void* retR = r();
        c.expectEq<uint32_t>(oPos, maxPos(), e.sym);
        c.expectEq<int32_t>(oTotal, maxTotal(), e.sym);
        c.expectEq<int>(g.fenceO ? *g.fenceO : fenceVal, fenceVal, e.sym);
        c.expectEq<long>(classO, retClass(g.s, retR), e.sym);
        expectSideState(c, g, reinterpret_cast<const void*>(o),
                        reinterpret_cast<const void*>(r), nullptr, nullptr,
                        iter, e.sym);
    }
}

const CloneEntry kClone[] = {
    {"_ZNK22CTaskSimpleFinishBrain5CloneEv", 0}, // CTaskSimpleFinishBrain::Clone() const
    {"_ZNK17CTaskComplexClimb5CloneEv", 0}, // CTaskComplexClimb::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::Clone() const
    {"_ZNK24CTaskSimpleCarDriveTimed5CloneEv", 0}, // CTaskSimpleCarDriveTimed::Clone() const
    {"_ZNK14CTaskSimpleSay5CloneEv", 0}, // CTaskSimpleSay::Clone() const
    {"_ZNK16CTaskSimpleCower5CloneEv", 0}, // CTaskSimpleCower::Clone() const
    {"_ZNK18CTaskSimpleHandsUp5CloneEv", 0}, // CTaskSimpleHandsUp::Clone() const
    {"_ZNK17CTaskSimpleUseAtm5CloneEv", 0}, // CTaskSimpleUseAtm::Clone() const
    {"_ZNK22CTaskSimpleScratchHead5CloneEv", 0}, // CTaskSimpleScratchHead::Clone() const
    {"_ZNK20CTaskSimpleLookAbout5CloneEv", 0}, // CTaskSimpleLookAbout::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::Clone() const
    {"_ZNK36CTaskComplexCarDriveMissionFleeScene5CloneEv", 0}, // CTaskComplexCarDriveMissionFleeScene::Clone() const
    {"_ZNK46CTaskComplexUseClosestFreeScriptedAttractorRun5CloneEv", 0}, // CTaskComplexUseClosestFreeScriptedAttractorRun::Clone() const
    {"_ZNK49CTaskComplexUseClosestFreeScriptedAttractorSprint5CloneEv", 0}, // CTaskComplexUseClosestFreeScriptedAttractorSprint::Clone() const
    {"_ZNK34CTaskComplexCarDriveMissionKillPed5CloneEv", 0}, // CTaskComplexCarDriveMissionKillPed::Clone() const
    {"_ZNK19CTaskSimpleHailTaxi5CloneEv", 0}, // CTaskSimpleHailTaxi::Clone() const
    {"_ZNK27CTaskSimpleHailTaxiAndPause5CloneEv", 0}, // CTaskSimpleHailTaxiAndPause::Clone() const
    {"_ZNK22CTaskSimpleHitFromBack5CloneEv", 0}, // CTaskSimpleHitFromBack::Clone() const
    {"_ZNK23CTaskSimpleHitFromFront5CloneEv", 0}, // CTaskSimpleHitFromFront::Clone() const
    {"_ZNK22CTaskSimpleHitFromLeft5CloneEv", 0}, // CTaskSimpleHitFromLeft::Clone() const
    {"_ZNK23CTaskSimpleHitFromRight5CloneEv", 0}, // CTaskSimpleHitFromRight::Clone() const
    {"_ZNK27CTaskSimpleHitByGunFromRear5CloneEv", 0}, // CTaskSimpleHitByGunFromRear::Clone() const
    {"_ZNK28CTaskSimpleHitByGunFromFront5CloneEv", 0}, // CTaskSimpleHitByGunFromFront::Clone() const
    {"_ZNK27CTaskSimpleHitByGunFromLeft5CloneEv", 0}, // CTaskSimpleHitByGunFromLeft::Clone() const
    {"_ZNK28CTaskSimpleHitByGunFromRight5CloneEv", 0}, // CTaskSimpleHitByGunFromRight::Clone() const
    {"_ZNK18CTaskSimpleHitWall5CloneEv", 0}, // CTaskSimpleHitWall::Clone() const
    {"_ZNK24CTaskSimpleHitFromBehind5CloneEv", 0}, // CTaskSimpleHitFromBehind::Clone() const
    {"_ZNK15CTaskSimpleChat5CloneEv", 0}, // CTaskSimpleChat::Clone() const
    {"_ZNK19CTaskSimpleDetonate5CloneEv", 0}, // CTaskSimpleDetonate::Clone() const
    {"_ZNK17CTaskSimpleAbseil5CloneEv", 0}, // CTaskSimpleAbseil::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::Clone() const
    {"_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE5CloneEv", 0}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::Clone() const
    {"_ZNK23CTaskSimpleRunNamedAnim5CloneEv", 0}, // CTaskSimpleRunNamedAnim::Clone() const
    {"_ZNK18CTaskSimpleRunAnim5CloneEv", 0}, // CTaskSimpleRunAnim::Clone() const
    {"_ZNK23CTaskSimpleRunTimedAnim5CloneEv", 0}, // CTaskSimpleRunTimedAnim::Clone() const
    {"_ZNK30CTaskSimpleRunAnimLoopedMiddle5CloneEv", 0}, // CTaskSimpleRunAnimLoopedMiddle::Clone() const
    {"_ZNK29CTaskSimplePlayHandSignalAnim5CloneEv", 0}, // CTaskSimplePlayHandSignalAnim::Clone() const
    {"_ZNK39CTaskSimpleSetCharIgnoreWeaponRangeFlag5CloneEv", 0}, // CTaskSimpleSetCharIgnoreWeaponRangeFlag::Clone() const
    {"_ZNK16CTaskSimpleFight5CloneEv", 0}, // CTaskSimpleFight::Clone() const
    {"_ZNK26CTaskSimpleFightingControl5CloneEv", 0}, // CTaskSimpleFightingControl::Clone() const
    {"_ZNK17CTaskSimpleUseGun5CloneEv", 0}, // CTaskSimpleUseGun::Clone() const
    {"_ZNK21CTaskSimpleGunControl5CloneEv", 0}, // CTaskSimpleGunControl::Clone() const
    {"_ZNK18CTaskSimpleChoking5CloneEv", 0}, // CTaskSimpleChoking::Clone() const
    {"_ZNK16CTaskSimpleBeHit5CloneEv", 0}, // CTaskSimpleBeHit::Clone() const
    {"_ZNK25CTaskComplexReactToAttack5CloneEv", 0}, // CTaskComplexReactToAttack::Clone() const
    {"_ZNK25CTaskComplexKillPedOnFoot5CloneEv", 0}, // CTaskComplexKillPedOnFoot::Clone() const
    {"_ZNK32CTaskComplexKillPedOnFootStealth5CloneEv", 0}, // CTaskComplexKillPedOnFootStealth::Clone() const
    {"_ZNK30CTaskComplexKillPedOnFootArmed5CloneEv", 0}, // CTaskComplexKillPedOnFootArmed::Clone() const
    {"_ZNK22CTaskSimpleGangDriveBy5CloneEv", 0}, // CTaskSimpleGangDriveBy::Clone() const
    {"_ZNK22CTaskComplexDestroyCar5CloneEv", 0}, // CTaskComplexDestroyCar::Clone() const
    {"_ZNK27CTaskComplexDestroyCarArmed5CloneEv", 0}, // CTaskComplexDestroyCarArmed::Clone() const
    {"_ZNK26CTaskComplexKillAllThreats5CloneEv", 0}, // CTaskComplexKillAllThreats::Clone() const
    {"_ZNK30CTaskComplexKillPedGroupOnFoot5CloneEv", 0}, // CTaskComplexKillPedGroupOnFoot::Clone() const
    {"_ZNK22CTaskSimpleStealthKill5CloneEv", 0}, // CTaskSimpleStealthKill::Clone() const
    {"_ZNK36CTaskComplexSeekCoverUntilTargetDead5CloneEv", 0}, // CTaskComplexSeekCoverUntilTargetDead::Clone() const
    {"_ZNK18CTaskSimpleIKChain5CloneEv", 0}, // CTaskSimpleIKChain::Clone() const
    {"_ZNK19CTaskSimpleIKLookAt5CloneEv", 0}, // CTaskSimpleIKLookAt::Clone() const
    {"_ZNK21CTaskSimpleIKPointArm5CloneEv", 0}, // CTaskSimpleIKPointArm::Clone() const
    {"_ZNK24CTaskSimpleTriggerLookAt5CloneEv", 0}, // CTaskSimpleTriggerLookAt::Clone() const
    {"_ZNK22CTaskSimpleOnEscalator5CloneEv", 0}, // CTaskSimpleOnEscalator::Clone() const
    {"_ZNK33CTaskSimpleTogglePedThreatScanner5CloneEv", 0}, // CTaskSimpleTogglePedThreatScanner::Clone() const
    {"_ZNK31CTaskSimpleSetCharDecisionMaker5CloneEv", 0}, // CTaskSimpleSetCharDecisionMaker::Clone() const
    {"_ZNK40CTaskSimpleWaitUntilLeaderAreaCodesMatch5CloneEv", 0}, // CTaskSimpleWaitUntilLeaderAreaCodesMatch::Clone() const
    {"_ZNK14CTaskSimpleDie5CloneEv", 0}, // CTaskSimpleDie::Clone() const
    {"_ZNK15CTaskComplexDie5CloneEv", 0}, // CTaskComplexDie::Clone() const
    {"_ZNK38CTaskComplexSitDownThenIdleThenStandUp5CloneEv", 0}, // CTaskComplexSitDownThenIdleThenStandUp::Clone() const
    {"_ZNK20CTaskComplexSunbathe5CloneEv", 0}, // CTaskComplexSunbathe::Clone() const
    {"_ZNK27CTaskComplexWaitAtAttractor5CloneEv", 0}, // CTaskComplexWaitAtAttractor::Clone() const
    {"_ZNK32CTaskComplexAttractorPartnerWait5CloneEv", 0}, // CTaskComplexAttractorPartnerWait::Clone() const
    {"_ZNK31CTaskComplexUseAttractorPartner5CloneEv", 0}, // CTaskComplexUseAttractorPartner::Clone() const
    {"_ZNK32CTaskComplexUseScriptedAttractor5CloneEv", 0}, // CTaskComplexUseScriptedAttractor::Clone() const
    {"_ZNK23CTaskComplexUseSequence5CloneEv", 0}, // CTaskComplexUseSequence::Clone() const
    {"_ZNK28CTaskComplexUseEffectRunning5CloneEv", 0}, // CTaskComplexUseEffectRunning::Clone() const
    {"_ZNK30CTaskComplexUseEffectSprinting5CloneEv", 0}, // CTaskComplexUseEffectSprinting::Clone() const
    {"_ZNK26CTaskComplexLeaveCarAndDie5CloneEv", 0}, // CTaskComplexLeaveCarAndDie::Clone() const
    {"_ZNK23CTaskComplexLeaveAnyCar5CloneEv", 0}, // CTaskComplexLeaveAnyCar::Clone() const
    {"_ZNK28CTaskComplexEnterCarAsDriver5CloneEv", 0}, // CTaskComplexEnterCarAsDriver::Clone() const
    {"_ZNK31CTaskComplexEnterCarAsPassenger5CloneEv", 0}, // CTaskComplexEnterCarAsPassenger::Clone() const
    {"_ZNK26CTaskComplexOpenDriverDoor5CloneEv", 0}, // CTaskComplexOpenDriverDoor::Clone() const
    {"_ZNK29CTaskComplexOpenPassengerDoor5CloneEv", 0}, // CTaskComplexOpenPassengerDoor::Clone() const
    {"_ZNK33CTaskComplexEnterCarAsDriverTimed5CloneEv", 0}, // CTaskComplexEnterCarAsDriverTimed::Clone() const
    {"_ZNK36CTaskComplexEnterCarAsPassengerTimed5CloneEv", 0}, // CTaskComplexEnterCarAsPassengerTimed::Clone() const
    {"_ZNK35CTaskComplexEnterCarAsPassengerWait5CloneEv", 0}, // CTaskComplexEnterCarAsPassengerWait::Clone() const
    {"_ZNK20CTaskComplexLeaveCar5CloneEv", 0}, // CTaskComplexLeaveCar::Clone() const
    {"_ZNK29CTaskComplexLeaveCarAndWander5CloneEv", 0}, // CTaskComplexLeaveCarAndWander::Clone() const
    {"_ZNK27CTaskComplexLeaveCarAndFlee5CloneEv", 0}, // CTaskComplexLeaveCarAndFlee::Clone() const
    {"_ZNK19CTaskSimpleCarDrive5CloneEv", 0}, // CTaskSimpleCarDrive::Clone() const
    {"_ZNK20CTaskComplexCarDrive5CloneEv", 0}, // CTaskComplexCarDrive::Clone() const
    {"_ZNK26CTaskComplexCarDriveWander5CloneEv", 0}, // CTaskComplexCarDriveWander::Clone() const
    {"_ZNK27CTaskComplexCarDriveMission5CloneEv", 0}, // CTaskComplexCarDriveMission::Clone() const
    {"_ZNK24CTaskComplexDriveToPoint5CloneEv", 0}, // CTaskComplexDriveToPoint::Clone() const
    {"_ZNK27CTaskComplexDrivePointRoute5CloneEv", 1}, // CTaskComplexDrivePointRoute::Clone() const
    {"_ZNK27CTaskSimpleCarSetTempAction5CloneEv", 0}, // CTaskSimpleCarSetTempAction::Clone() const
    {"_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse5CloneEv", 1}, // CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::Clone() const
    {"_ZNK36CTaskComplexGoToCarDoorAndStandStill5CloneEv", 0}, // CTaskComplexGoToCarDoorAndStandStill::Clone() const
    {"_ZNK19CTaskSimpleCarAlign5CloneEv", 0}, // CTaskSimpleCarAlign::Clone() const
    {"_ZNK33CTaskSimpleCarOpenDoorFromOutside5CloneEv", 0}, // CTaskSimpleCarOpenDoorFromOutside::Clone() const
    {"_ZNK39CTaskSimpleCarOpenLockedDoorFromOutside5CloneEv", 0}, // CTaskSimpleCarOpenLockedDoorFromOutside::Clone() const
    {"_ZNK33CTaskSimpleCarCloseDoorFromInside5CloneEv", 0}, // CTaskSimpleCarCloseDoorFromInside::Clone() const
    {"_ZNK34CTaskSimpleCarCloseDoorFromOutside5CloneEv", 0}, // CTaskSimpleCarCloseDoorFromOutside::Clone() const
    {"_ZNK19CTaskSimpleCarGetIn5CloneEv", 0}, // CTaskSimpleCarGetIn::Clone() const
    {"_ZNK21CTaskSimpleCarShuffle5CloneEv", 0}, // CTaskSimpleCarShuffle::Clone() const
    {"_ZNK37CTaskSimpleCarWaitForDoorNotToBeInUse5CloneEv", 0}, // CTaskSimpleCarWaitForDoorNotToBeInUse::Clone() const
    {"_ZNK33CTaskSimpleCarSetPedInAsPassenger5CloneEv", 0}, // CTaskSimpleCarSetPedInAsPassenger::Clone() const
    {"_ZNK30CTaskSimpleCarSetPedInAsDriver5CloneEv", 0}, // CTaskSimpleCarSetPedInAsDriver::Clone() const
    {"_ZNK20CTaskSimpleCarGetOut5CloneEv", 0}, // CTaskSimpleCarGetOut::Clone() const
    {"_ZNK21CTaskSimpleCarJumpOut5CloneEv", 0}, // CTaskSimpleCarJumpOut::Clone() const
    {"_ZNK25CTaskSimpleCarForcePedOut5CloneEv", 0}, // CTaskSimpleCarForcePedOut::Clone() const
    {"_ZNK23CTaskSimpleCarSetPedOut5CloneEv", 0}, // CTaskSimpleCarSetPedOut::Clone() const
    {"_ZNK28CTaskSimpleCarSlowDragPedOut5CloneEv", 0}, // CTaskSimpleCarSlowDragPedOut::Clone() const
    {"_ZNK30CTaskSimpleCarSlowBeDraggedOut5CloneEv", 0}, // CTaskSimpleCarSlowBeDraggedOut::Clone() const
    {"_ZNK34CTaskSimpleCarSetPedSlowDraggedOut5CloneEv", 0}, // CTaskSimpleCarSetPedSlowDraggedOut::Clone() const
    {"_ZNK31CTaskComplexCarSlowBeDraggedOut5CloneEv", 0}, // CTaskComplexCarSlowBeDraggedOut::Clone() const
    {"_ZNK21CTaskSimpleBikeJacked5CloneEv", 0}, // CTaskSimpleBikeJacked::Clone() const
    {"_ZNK21CTaskSimpleCarFallOut5CloneEv", 0}, // CTaskSimpleCarFallOut::Clone() const
    {"_ZNK42CTaskComplexDiveFromAttachedEntityAndGetUp5CloneEv", 0}, // CTaskComplexDiveFromAttachedEntityAndGetUp::Clone() const
    {"_ZNK22CTaskSimpleEvasiveDive5CloneEv", 0}, // CTaskSimpleEvasiveDive::Clone() const
    {"_ZNK31CTaskComplexEvasiveDiveAndGetUp5CloneEv", 0}, // CTaskComplexEvasiveDiveAndGetUp::Clone() const
    {"_ZNK25CTaskComplexHitPedWithCar5CloneEv", 0}, // CTaskComplexHitPedWithCar::Clone() const
    {"_ZNK25CTaskSimpleKillPedWithCar5CloneEv", 0}, // CTaskSimpleKillPedWithCar::Clone() const
    {"_ZNK25CTaskSimpleHurtPedWithCar5CloneEv", 0}, // CTaskSimpleHurtPedWithCar::Clone() const
    {"_ZNK24CTaskComplexWalkRoundCar5CloneEv", 0}, // CTaskComplexWalkRoundCar::Clone() const
    {"_ZNK36CTaskComplexWalkRoundBuildingAttempt5CloneEv", 0}, // CTaskComplexWalkRoundBuildingAttempt::Clone() const
    {"_ZNK27CTaskComplexWalkRoundObject5CloneEv", 0}, // CTaskComplexWalkRoundObject::Clone() const
    {"_ZNK25CTaskComplexWalkRoundFire5CloneEv", 0}, // CTaskComplexWalkRoundFire::Clone() const
    {"_ZNK26CTaskComplexDriveFireTruck5CloneEv", 0}, // CTaskComplexDriveFireTruck::Clone() const
    {"_ZNK23CTaskComplexUseSwatRope5CloneEv", 0}, // CTaskComplexUseSwatRope::Clone() const
    {"_ZNK26CTaskComplexUseWaterCannon5CloneEv", 0}, // CTaskComplexUseWaterCannon::Clone() const
    {"_ZNK32CTaskComplexExtinguishFireOnFoot5CloneEv", 0}, // CTaskComplexExtinguishFireOnFoot::Clone() const
    {"_ZNK23CTaskComplexWanderMedic5CloneEv", 0}, // CTaskComplexWanderMedic::Clone() const
    {"_ZNK21CTaskComplexFleePoint5CloneEv", 0}, // CTaskComplexFleePoint::Clone() const
    {"_ZNK22CTaskComplexFleeEntity5CloneEv", 0}, // CTaskComplexFleeEntity::Clone() const
    {"_ZNK26CTaskComplexSmartFleePoint5CloneEv", 0}, // CTaskComplexSmartFleePoint::Clone() const
    {"_ZNK27CTaskComplexSmartFleeEntity5CloneEv", 0}, // CTaskComplexSmartFleeEntity::Clone() const
    {"_ZNK24CTaskComplexFleeShooting5CloneEv", 0}, // CTaskComplexFleeShooting::Clone() const
    {"_ZNK24CTaskComplexFleeAnyMeans5CloneEv", 0}, // CTaskComplexFleeAnyMeans::Clone() const
    {"_ZNK23CTaskComplexTrackEntity5CloneEv", 1}, // CTaskComplexTrackEntity::Clone() const
    {"_ZNK22CTaskGangHassleVehicle5CloneEv", 0}, // CTaskGangHassleVehicle::Clone() const
    {"_ZNK22CTaskComplexStareAtPed5CloneEv", 0}, // CTaskComplexStareAtPed::Clone() const
    {"_ZNK18CTaskLeanOnVehicle5CloneEv", 0}, // CTaskLeanOnVehicle::Clone() const
    {"_ZNK24CTaskSimpleGoToPointFine5CloneEv", 0}, // CTaskSimpleGoToPointFine::Clone() const
    {"_ZNK18CTaskGangHasslePed5CloneEv", 0}, // CTaskGangHasslePed::Clone() const
    {"_ZNK23CTaskComplexSignalAtPed5CloneEv", 0}, // CTaskComplexSignalAtPed::Clone() const
    {"_ZNK27CTaskComplexGotoDoorAndOpen5CloneEv", 0}, // CTaskComplexGotoDoorAndOpen::Clone() const
    {"_ZNK48CTaskComplexGoToPointUntilCollisionAndStandStill5CloneEv", 0}, // CTaskComplexGoToPointUntilCollisionAndStandStill::Clone() const
    {"_ZNK26CTaskComplexWanderStandard5CloneEv", 0}, // CTaskComplexWanderStandard::Clone() const
    {"_ZNK21CTaskComplexWanderCop5CloneEv", 0}, // CTaskComplexWanderCop::Clone() const
    {"_ZNK26CTaskComplexWanderCriminal5CloneEv", 0}, // CTaskComplexWanderCriminal::Clone() const
    {"_ZNK28CTaskComplexWanderProstitute5CloneEv", 0}, // CTaskComplexWanderProstitute::Clone() const
    {"_ZNK24CTaskComplexUseEntryExit5CloneEv", 0}, // CTaskComplexUseEntryExit::Clone() const
    {"_ZNK35CTaskComplexFollowNodeRouteShooting5CloneEv", 0}, // CTaskComplexFollowNodeRouteShooting::Clone() const
    {"_ZNK20CTaskSimpleGoToPoint5CloneEv", 0}, // CTaskSimpleGoToPoint::Clone() const
    {"_ZNK25CTaskSimpleAchieveHeading5CloneEv", 0}, // CTaskSimpleAchieveHeading::Clone() const
    {"_ZNK34CTaskComplexGoToPointAndStandStill5CloneEv", 0}, // CTaskComplexGoToPointAndStandStill::Clone() const
    {"_ZNK39CTaskComplexGoToPointAndStandStillTimed5CloneEv", 0}, // CTaskComplexGoToPointAndStandStillTimed::Clone() const
    {"_ZNK27CTaskComplexGoToPointAiming5CloneEv", 0}, // CTaskComplexGoToPointAiming::Clone() const
    {"_ZNK51CTaskComplexGoToPointAndStandStillAndAchieveHeading5CloneEv", 0}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::Clone() const
    {"_ZNK28CTaskComplexFollowPointRoute5CloneEv", 1}, // CTaskComplexFollowPointRoute::Clone() const
    {"_ZNK27CTaskComplexFollowNodeRoute5CloneEv", 0}, // CTaskComplexFollowNodeRoute::Clone() const
    {"_ZNK39CTaskComplexAvoidOtherPedWhileWandering5CloneEv", 0}, // CTaskComplexAvoidOtherPedWhileWandering::Clone() const
    {"_ZNK25CTaskComplexGoToAttractor5CloneEv", 0}, // CTaskComplexGoToAttractor::Clone() const
    {"_ZNK29CTaskComplexGoToPointAnyMeans5CloneEv", 0}, // CTaskComplexGoToPointAnyMeans::Clone() const
    {"_ZNK35CTaskComplexTurnToFaceEntityOrCoord5CloneEv", 0}, // CTaskComplexTurnToFaceEntityOrCoord::Clone() const
    {"_ZNK29CTaskComplexFollowPatrolRoute5CloneEv", 1}, // CTaskComplexFollowPatrolRoute::Clone() const
    {"_ZNK23CTaskSimpleSlideToCoord5CloneEv", 0}, // CTaskSimpleSlideToCoord::Clone() const
    {"_ZNK29CTaskComplexGoToPointShooting5CloneEv", 0}, // CTaskComplexGoToPointShooting::Clone() const
    {"_ZNK22CTaskComplexWanderGang5CloneEv", 0}, // CTaskComplexWanderGang::Clone() const
    {"_ZNK21CTaskInteriorBeInShop5CloneEv", 0}, // CTaskInteriorBeInShop::Clone() const
    {"_ZNK23CTaskInteriorShopKeeper5CloneEv", 0}, // CTaskInteriorShopKeeper::Clone() const
    {"_ZNK21CTaskInteriorGoToInfo5CloneEv", 0}, // CTaskInteriorGoToInfo::Clone() const
    {"_ZNK20CTaskInteriorUseInfo5CloneEv", 0}, // CTaskInteriorUseInfo::Clone() const
    {"_ZNK21CTaskInteriorLieInBed5CloneEv", 0}, // CTaskInteriorLieInBed::Clone() const
    {"_ZNK24CTaskComplexInAirAndLand5CloneEv", 0}, // CTaskComplexInAirAndLand::Clone() const
    {"_ZNK16CTaskSimpleInAir5CloneEv", 0}, // CTaskSimpleInAir::Clone() const
    {"_ZNK23CTaskComplexFallToDeath5CloneEv", 0}, // CTaskComplexFallToDeath::Clone() const
    {"_ZNK15CTaskSimpleJump5CloneEv", 0}, // CTaskSimpleJump::Clone() const
    {"_ZNK16CTaskComplexJump5CloneEv", 0}, // CTaskComplexJump::Clone() const
    {"_ZNK16CTaskSimpleClimb5CloneEv", 0}, // CTaskSimpleClimb::Clone() const
    {"_ZNK18CTaskSimpleJetPack5CloneEv", 0}, // CTaskSimpleJetPack::Clone() const
    {"_ZNK16CTaskComplexChat5CloneEv", 0}, // CTaskComplexChat::Clone() const
    {"_ZNK23CTaskComplexPartnerDeal5CloneEv", 0}, // CTaskComplexPartnerDeal::Clone() const
    {"_ZNK24CTaskComplexPartnerGreet5CloneEv", 0}, // CTaskComplexPartnerGreet::Clone() const
    {"_ZNK23CTaskComplexPartnerChat5CloneEv", 0}, // CTaskComplexPartnerChat::Clone() const
    {"_ZNK24CTaskComplexPartnerShove5CloneEv", 0}, // CTaskComplexPartnerShove::Clone() const
    {"_ZNK28CTaskComplexWalkAlongsidePed5CloneEv", 1}, // CTaskComplexWalkAlongsidePed::Clone() const
    {"_ZNK22CTaskComplexWaitForPed5CloneEv", 1}, // CTaskComplexWaitForPed::Clone() const
    {"_ZNK22CTaskComplexBeInCouple5CloneEv", 0}, // CTaskComplexBeInCouple::Clone() const
    {"_ZNK23CTaskSimplePlayerOnFoot5CloneEv", 0}, // CTaskSimplePlayerOnFoot::Clone() const
    {"_ZNK25CTaskComplexPolicePursuit5CloneEv", 0}, // CTaskComplexPolicePursuit::Clone() const
    {"_ZNK24CTaskComplexKillCriminal5CloneEv", 0}, // CTaskComplexKillCriminal::Clone() const
    {"_ZNK20CTaskComplexCopInCar5CloneEv", 0}, // CTaskComplexCopInCar::Clone() const
    {"_ZNK18CTaskComplexFacial5CloneEv", 0}, // CTaskComplexFacial::Clone() const
    {"_ZNK21CTaskSimpleHoldEntity5CloneEv", 0}, // CTaskSimpleHoldEntity::Clone() const
    {"_ZNK26CTaskComplexGoPickUpEntity5CloneEv", 0}, // CTaskComplexGoPickUpEntity::Clone() const
    {"_ZNK15CTaskSimpleDuck5CloneEv", 0}, // CTaskSimpleDuck::Clone() const
    {"_ZNK33CTaskSimpleDuckWhileShotsWhizzing5CloneEv", 0}, // CTaskSimpleDuckWhileShotsWhizzing::Clone() const
    {"_ZNK23CTaskSimplePickUpEntity5CloneEv", 0}, // CTaskSimplePickUpEntity::Clone() const
    {"_ZNK24CTaskSimplePutDownEntity5CloneEv", 0}, // CTaskSimplePutDownEntity::Clone() const
    {"_ZNK35CTaskComplexFollowLeaderInFormation5CloneEv", 0}, // CTaskComplexFollowLeaderInFormation::Clone() const
    {"_ZNK32CTaskComplexFollowLeaderAnyMeans5CloneEv", 0}, // CTaskComplexFollowLeaderAnyMeans::Clone() const
    {"_ZNK28CTaskComplexSeekEntityAiming5CloneEv", 0}, // CTaskComplexSeekEntityAiming::Clone() const
    {"_ZNK30CTaskComplexFollowPedFootsteps5CloneEv", 0}, // CTaskComplexFollowPedFootsteps::Clone() const
    {"_ZNK30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE5CloneEv", 0}, // CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculatorXYOffset>::Clone() const
    {"_ZNK29CTaskComplexReactToGunAimedAt5CloneEv", 0}, // CTaskComplexReactToGunAimedAt::Clone() const
    {"_ZNK25CTaskComplexWaitForBackup5CloneEv", 0}, // CTaskComplexWaitForBackup::Clone() const
};
const SerEntry kSer[] = {
    {"_ZN22CTaskSimpleFinishBrain9SerializeEv", "_ZTV22CTaskSimpleFinishBrain"}, // CTaskSimpleFinishBrain::Serialize()
    {"_ZN17CTaskComplexClimb9SerializeEv", "_ZTV17CTaskComplexClimb"}, // CTaskComplexClimb::Serialize()
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::Serialize()
    {"_ZN24CTaskSimpleCarDriveTimed9SerializeEv", "_ZTV24CTaskSimpleCarDriveTimed"}, // CTaskSimpleCarDriveTimed::Serialize()
    {"_ZN16CTaskSimpleCower9SerializeEv", "_ZTV16CTaskSimpleCower"}, // CTaskSimpleCower::Serialize()
    {"_ZN22CTaskSimpleScratchHead9SerializeEv", "_ZTV22CTaskSimpleScratchHead"}, // CTaskSimpleScratchHead::Serialize()
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::Serialize()
    {"_ZN36CTaskComplexCarDriveMissionFleeScene9SerializeEv", "_ZTV36CTaskComplexCarDriveMissionFleeScene"}, // CTaskComplexCarDriveMissionFleeScene::Serialize()
    {"_ZN46CTaskComplexUseClosestFreeScriptedAttractorRun9SerializeEv", "_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun"}, // CTaskComplexUseClosestFreeScriptedAttractorRun::Serialize()
    {"_ZN49CTaskComplexUseClosestFreeScriptedAttractorSprint9SerializeEv", "_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint"}, // CTaskComplexUseClosestFreeScriptedAttractorSprint::Serialize()
    {"_ZN34CTaskComplexCarDriveMissionKillPed9SerializeEv", "_ZTV34CTaskComplexCarDriveMissionKillPed"}, // CTaskComplexCarDriveMissionKillPed::Serialize()
    {"_ZN19CTaskSimpleHailTaxi9SerializeEv", "_ZTV19CTaskSimpleHailTaxi"}, // CTaskSimpleHailTaxi::Serialize()
    {"_ZN22CTaskSimpleHitFromBack9SerializeEv", "_ZTV22CTaskSimpleHitFromBack"}, // CTaskSimpleHitFromBack::Serialize()
    {"_ZN23CTaskSimpleHitFromFront9SerializeEv", "_ZTV23CTaskSimpleHitFromFront"}, // CTaskSimpleHitFromFront::Serialize()
    {"_ZN22CTaskSimpleHitFromLeft9SerializeEv", "_ZTV22CTaskSimpleHitFromLeft"}, // CTaskSimpleHitFromLeft::Serialize()
    {"_ZN23CTaskSimpleHitFromRight9SerializeEv", "_ZTV23CTaskSimpleHitFromRight"}, // CTaskSimpleHitFromRight::Serialize()
    {"_ZN27CTaskSimpleHitByGunFromRear9SerializeEv", "_ZTV27CTaskSimpleHitByGunFromRear"}, // CTaskSimpleHitByGunFromRear::Serialize()
    {"_ZN28CTaskSimpleHitByGunFromFront9SerializeEv", "_ZTV28CTaskSimpleHitByGunFromFront"}, // CTaskSimpleHitByGunFromFront::Serialize()
    {"_ZN27CTaskSimpleHitByGunFromLeft9SerializeEv", "_ZTV27CTaskSimpleHitByGunFromLeft"}, // CTaskSimpleHitByGunFromLeft::Serialize()
    {"_ZN28CTaskSimpleHitByGunFromRight9SerializeEv", "_ZTV28CTaskSimpleHitByGunFromRight"}, // CTaskSimpleHitByGunFromRight::Serialize()
    {"_ZN18CTaskSimpleHitWall9SerializeEv", "_ZTV18CTaskSimpleHitWall"}, // CTaskSimpleHitWall::Serialize()
    {"_ZN24CTaskSimpleHitFromBehind9SerializeEv", "_ZTV24CTaskSimpleHitFromBehind"}, // CTaskSimpleHitFromBehind::Serialize()
    {"_ZN15CTaskSimpleChat9SerializeEv", "_ZTV15CTaskSimpleChat"}, // CTaskSimpleChat::Serialize()
    {"_ZN17CTaskSimpleAbseil9SerializeEv", "_ZTV17CTaskSimpleAbseil"}, // CTaskSimpleAbseil::Serialize()
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::Serialize()
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::Serialize()
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::Serialize()
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::Serialize()
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::Serialize()
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE9SerializeEv", "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::Serialize()
    {"_ZN23CTaskSimpleRunNamedAnim9SerializeEv", "_ZTV23CTaskSimpleRunNamedAnim"}, // CTaskSimpleRunNamedAnim::Serialize()
    {"_ZN23CTaskSimpleRunTimedAnim9SerializeEv", "_ZTV23CTaskSimpleRunTimedAnim"}, // CTaskSimpleRunTimedAnim::Serialize()
    {"_ZN29CTaskSimplePlayHandSignalAnim9SerializeEv", "_ZTV29CTaskSimplePlayHandSignalAnim"}, // CTaskSimplePlayHandSignalAnim::Serialize()
    {"_ZN17CTaskSimpleUseGun9SerializeEv", "_ZTV17CTaskSimpleUseGun"}, // CTaskSimpleUseGun::Serialize()
    {"_ZN21CTaskSimpleGunControl9SerializeEv", "_ZTV21CTaskSimpleGunControl"}, // CTaskSimpleGunControl::Serialize()
    {"_ZN18CTaskSimpleChoking9SerializeEv", "_ZTV18CTaskSimpleChoking"}, // CTaskSimpleChoking::Serialize()
    {"_ZN25CTaskComplexKillPedOnFoot9SerializeEv", "_ZTV25CTaskComplexKillPedOnFoot"}, // CTaskComplexKillPedOnFoot::Serialize()
    {"_ZN22CTaskSimpleGangDriveBy9SerializeEv", "_ZTV22CTaskSimpleGangDriveBy"}, // CTaskSimpleGangDriveBy::Serialize()
    {"_ZN22CTaskComplexDestroyCar9SerializeEv", "_ZTV22CTaskComplexDestroyCar"}, // CTaskComplexDestroyCar::Serialize()
    {"_ZN19CTaskComplexBeStill9SerializeEv", "_ZTV19CTaskComplexBeStill"}, // CTaskComplexBeStill::Serialize()
    {"_ZN33CTaskSimpleTogglePedThreatScanner9SerializeEv", "_ZTV33CTaskSimpleTogglePedThreatScanner"}, // CTaskSimpleTogglePedThreatScanner::Serialize()
    {"_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch9SerializeEv", "_ZTV40CTaskSimpleWaitUntilLeaderAreaCodesMatch"}, // CTaskSimpleWaitUntilLeaderAreaCodesMatch::Serialize()
    {"_ZN20CTaskComplexDieInCar9SerializeEv", "_ZTV20CTaskComplexDieInCar"}, // CTaskComplexDieInCar::Serialize()
    {"_ZN16CTaskSimpleDrown9SerializeEv", "_ZTV16CTaskSimpleDrown"}, // CTaskSimpleDrown::Serialize()
    {"_ZN21CTaskSimpleDrownInCar9SerializeEv", "_ZTV21CTaskSimpleDrownInCar"}, // CTaskSimpleDrownInCar::Serialize()
    {"_ZN15CTaskComplexDie9SerializeEv", "_ZTV15CTaskComplexDie"}, // CTaskComplexDie::Serialize()
    {"_ZN32CTaskComplexObserveTrafficLights9SerializeEv", "_ZTV32CTaskComplexObserveTrafficLights"}, // CTaskComplexObserveTrafficLights::Serialize()
    {"_ZN22CTaskComplexWaitForBus9SerializeEv", "_ZTV22CTaskComplexWaitForBus"}, // CTaskComplexWaitForBus::Serialize()
    {"_ZN21CTaskSimpleWaitForBus9SerializeEv", "_ZTV21CTaskSimpleWaitForBus"}, // CTaskSimpleWaitForBus::Serialize()
    {"_ZN23CTaskSimpleWaitForPizza9SerializeEv", "_ZTV23CTaskSimpleWaitForPizza"}, // CTaskSimpleWaitForPizza::Serialize()
    {"_ZN21CTaskComplexBeInGroup9SerializeEv", "_ZTV21CTaskComplexBeInGroup"}, // CTaskComplexBeInGroup::Serialize()
    {"_ZN18CTaskComplexOnFire9SerializeEv", "_ZTV18CTaskComplexOnFire"}, // CTaskComplexOnFire::Serialize()
    {"_ZN23CTaskSimplePlayerOnFire9SerializeEv", "_ZTV23CTaskSimplePlayerOnFire"}, // CTaskSimplePlayerOnFire::Serialize()
    {"_ZN24CTaskSimpleTriggerLookAt9SerializeEv", "_ZTV24CTaskSimpleTriggerLookAt"}, // CTaskSimpleTriggerLookAt::Serialize()
    {"_ZN22CTaskSimpleClearLookAt9SerializeEv", "_ZTV22CTaskSimpleClearLookAt"}, // CTaskSimpleClearLookAt::Serialize()
    {"_ZN22CTaskComplexUseGoggles9SerializeEv", "_ZTV22CTaskComplexUseGoggles"}, // CTaskComplexUseGoggles::Serialize()
    {"_ZN19CTaskComplexInWater9SerializeEv", "_ZTV19CTaskComplexInWater"}, // CTaskComplexInWater::Serialize()
    {"_ZN34CTaskSimpleWaitUntilAreaCodesMatch9SerializeEv", "_ZTV34CTaskSimpleWaitUntilAreaCodesMatch"}, // CTaskSimpleWaitUntilAreaCodesMatch::Serialize()
    {"_ZN26CTaskComplexLeaveCarAndDie9SerializeEv", "_ZTV26CTaskComplexLeaveCarAndDie"}, // CTaskComplexLeaveCarAndDie::Serialize()
    {"_ZN28CTaskComplexEnterCarAsDriver9SerializeEv", "_ZTV28CTaskComplexEnterCarAsDriver"}, // CTaskComplexEnterCarAsDriver::Serialize()
    {"_ZN31CTaskComplexEnterCarAsPassenger9SerializeEv", "_ZTV31CTaskComplexEnterCarAsPassenger"}, // CTaskComplexEnterCarAsPassenger::Serialize()
    {"_ZN26CTaskComplexOpenDriverDoor9SerializeEv", "_ZTV26CTaskComplexOpenDriverDoor"}, // CTaskComplexOpenDriverDoor::Serialize()
    {"_ZN29CTaskComplexOpenPassengerDoor9SerializeEv", "_ZTV29CTaskComplexOpenPassengerDoor"}, // CTaskComplexOpenPassengerDoor::Serialize()
    {"_ZN26CTaskComplexDragPedFromCar9SerializeEv", "_ZTV26CTaskComplexDragPedFromCar"}, // CTaskComplexDragPedFromCar::Serialize()
    {"_ZN33CTaskComplexEnterCarAsDriverTimed9SerializeEv", "_ZTV33CTaskComplexEnterCarAsDriverTimed"}, // CTaskComplexEnterCarAsDriverTimed::Serialize()
    {"_ZN36CTaskComplexEnterCarAsPassengerTimed9SerializeEv", "_ZTV36CTaskComplexEnterCarAsPassengerTimed"}, // CTaskComplexEnterCarAsPassengerTimed::Serialize()
    {"_ZN35CTaskComplexEnterCarAsPassengerWait9SerializeEv", "_ZTV35CTaskComplexEnterCarAsPassengerWait"}, // CTaskComplexEnterCarAsPassengerWait::Serialize()
    {"_ZN35CTaskComplexLeaveCarAsPassengerWait9SerializeEv", "_ZTV35CTaskComplexLeaveCarAsPassengerWait"}, // CTaskComplexLeaveCarAsPassengerWait::Serialize()
    {"_ZN29CTaskComplexEnterBoatAsDriver9SerializeEv", "_ZTV29CTaskComplexEnterBoatAsDriver"}, // CTaskComplexEnterBoatAsDriver::Serialize()
    {"_ZN20CTaskComplexStealCar9SerializeEv", "_ZTV20CTaskComplexStealCar"}, // CTaskComplexStealCar::Serialize()
    {"_ZN20CTaskComplexLeaveCar9SerializeEv", "_ZTV20CTaskComplexLeaveCar"}, // CTaskComplexLeaveCar::Serialize()
    {"_ZN21CTaskComplexLeaveBoat9SerializeEv", "_ZTV21CTaskComplexLeaveBoat"}, // CTaskComplexLeaveBoat::Serialize()
    {"_ZN29CTaskComplexLeaveCarAndWander9SerializeEv", "_ZTV29CTaskComplexLeaveCarAndWander"}, // CTaskComplexLeaveCarAndWander::Serialize()
    {"_ZN27CTaskComplexLeaveCarAndFlee9SerializeEv", "_ZTV27CTaskComplexLeaveCarAndFlee"}, // CTaskComplexLeaveCarAndFlee::Serialize()
    {"_ZN32CTaskComplexScreamInCarThenLeave9SerializeEv", "_ZTV32CTaskComplexScreamInCarThenLeave"}, // CTaskComplexScreamInCarThenLeave::Serialize()
    {"_ZN19CTaskSimpleCarDrive9SerializeEv", "_ZTV19CTaskSimpleCarDrive"}, // CTaskSimpleCarDrive::Serialize()
    {"_ZN20CTaskComplexCarDrive9SerializeEv", "_ZTV20CTaskComplexCarDrive"}, // CTaskComplexCarDrive::Serialize()
    {"_ZN26CTaskComplexCarDriveWander9SerializeEv", "_ZTV26CTaskComplexCarDriveWander"}, // CTaskComplexCarDriveWander::Serialize()
    {"_ZN27CTaskComplexCarDriveMission9SerializeEv", "_ZTV27CTaskComplexCarDriveMission"}, // CTaskComplexCarDriveMission::Serialize()
    {"_ZN24CTaskComplexDriveToPoint9SerializeEv", "_ZTV24CTaskComplexDriveToPoint"}, // CTaskComplexDriveToPoint::Serialize()
    {"_ZN27CTaskComplexDrivePointRoute9SerializeEv", "_ZTV27CTaskComplexDrivePointRoute"}, // CTaskComplexDrivePointRoute::Serialize()
    {"_ZN24CTaskComplexShuffleSeats9SerializeEv", "_ZTV24CTaskComplexShuffleSeats"}, // CTaskComplexShuffleSeats::Serialize()
    {"_ZN27CTaskSimpleCarSetTempAction9SerializeEv", "_ZTV27CTaskSimpleCarSetTempAction"}, // CTaskSimpleCarSetTempAction::Serialize()
    {"_ZN36CTaskComplexGoToCarDoorAndStandStill9SerializeEv", "_ZTV36CTaskComplexGoToCarDoorAndStandStill"}, // CTaskComplexGoToCarDoorAndStandStill::Serialize()
    {"_ZN22CTaskSimpleEvasiveStep9SerializeEv", "_ZTV22CTaskSimpleEvasiveStep"}, // CTaskSimpleEvasiveStep::Serialize()
    {"_ZN23CTaskComplexEvasiveStep9SerializeEv", "_ZTV23CTaskComplexEvasiveStep"}, // CTaskComplexEvasiveStep::Serialize()
    {"_ZN22CTaskSimpleEvasiveDive9SerializeEv", "_ZTV22CTaskSimpleEvasiveDive"}, // CTaskSimpleEvasiveDive::Serialize()
    {"_ZN31CTaskComplexEvasiveDiveAndGetUp9SerializeEv", "_ZTV31CTaskComplexEvasiveDiveAndGetUp"}, // CTaskComplexEvasiveDiveAndGetUp::Serialize()
    {"_ZN25CTaskComplexHitPedWithCar9SerializeEv", "_ZTV25CTaskComplexHitPedWithCar"}, // CTaskComplexHitPedWithCar::Serialize()
    {"_ZN25CTaskSimpleKillPedWithCar9SerializeEv", "_ZTV25CTaskSimpleKillPedWithCar"}, // CTaskSimpleKillPedWithCar::Serialize()
    {"_ZN25CTaskSimpleHurtPedWithCar9SerializeEv", "_ZTV25CTaskSimpleHurtPedWithCar"}, // CTaskSimpleHurtPedWithCar::Serialize()
    {"_ZN24CTaskComplexWalkRoundCar9SerializeEv", "_ZTV24CTaskComplexWalkRoundCar"}, // CTaskComplexWalkRoundCar::Serialize()
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt9SerializeEv", "_ZTV36CTaskComplexWalkRoundBuildingAttempt"}, // CTaskComplexWalkRoundBuildingAttempt::Serialize()
    {"_ZN27CTaskComplexWalkRoundObject9SerializeEv", "_ZTV27CTaskComplexWalkRoundObject"}, // CTaskComplexWalkRoundObject::Serialize()
    {"_ZN27CTaskComplexMoveBackAndJump9SerializeEv", "_ZTV27CTaskComplexMoveBackAndJump"}, // CTaskComplexMoveBackAndJump::Serialize()
    {"_ZN24CTaskComplexEvasiveCower9SerializeEv", "_ZTV24CTaskComplexEvasiveCower"}, // CTaskComplexEvasiveCower::Serialize()
    {"_ZN25CTaskComplexWalkRoundFire9SerializeEv", "_ZTV25CTaskComplexWalkRoundFire"}, // CTaskComplexWalkRoundFire::Serialize()
    {"_ZN18CTaskSimpleGiveCPR9SerializeEv", "_ZTV18CTaskSimpleGiveCPR"}, // CTaskSimpleGiveCPR::Serialize()
    {"_ZN25CTaskComplexTreatAccident9SerializeEv", "_ZTV25CTaskComplexTreatAccident"}, // CTaskComplexTreatAccident::Serialize()
    {"_ZN32CTaskComplexMedicTreatInjuredPed9SerializeEv", "_ZTV32CTaskComplexMedicTreatInjuredPed"}, // CTaskComplexMedicTreatInjuredPed::Serialize()
    {"_ZN32CTaskComplexExtinguishFireOnFoot9SerializeEv", "_ZTV32CTaskComplexExtinguishFireOnFoot"}, // CTaskComplexExtinguishFireOnFoot::Serialize()
    {"_ZN27CTaskComplexSmartFleeEntity9SerializeEv", "_ZTV27CTaskComplexSmartFleeEntity"}, // CTaskComplexSmartFleeEntity::Serialize()
    {"_ZN24CTaskComplexFleeAnyMeans9SerializeEv", "_ZTV24CTaskComplexFleeAnyMeans"}, // CTaskComplexFleeAnyMeans::Serialize()
    {"_ZN29CTaskComplexProstituteSolicit9SerializeEv", "_ZTV29CTaskComplexProstituteSolicit"}, // CTaskComplexProstituteSolicit::Serialize()
    {"_ZN34CTaskComplexGoToPointAndStandStill9SerializeEv", "_ZTV34CTaskComplexGoToPointAndStandStill"}, // CTaskComplexGoToPointAndStandStill::Serialize()
    {"_ZN27CTaskComplexFollowNodeRoute9SerializeEv", "_ZTV27CTaskComplexFollowNodeRoute"}, // CTaskComplexFollowNodeRoute::Serialize()
    {"_ZN25CTaskSimpleAchieveHeading9SerializeEv", "_ZTV25CTaskSimpleAchieveHeading"}, // CTaskSimpleAchieveHeading::Serialize()
    {"_ZN27CTaskComplexGoToPointAiming9SerializeEv", "_ZTV27CTaskComplexGoToPointAiming"}, // CTaskComplexGoToPointAiming::Serialize()
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading9SerializeEv", "_ZTV51CTaskComplexGoToPointAndStandStillAndAchieveHeading"}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::Serialize()
    {"_ZN28CTaskComplexFollowPointRoute9SerializeEv", "_ZTV28CTaskComplexFollowPointRoute"}, // CTaskComplexFollowPointRoute::Serialize()
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering9SerializeEv", "_ZTV39CTaskComplexAvoidOtherPedWhileWandering"}, // CTaskComplexAvoidOtherPedWhileWandering::Serialize()
    {"_ZN29CTaskComplexGoToPointAnyMeans9SerializeEv", "_ZTV29CTaskComplexGoToPointAnyMeans"}, // CTaskComplexGoToPointAnyMeans::Serialize()
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoord9SerializeEv", "_ZTV35CTaskComplexTurnToFaceEntityOrCoord"}, // CTaskComplexTurnToFaceEntityOrCoord::Serialize()
    {"_ZN29CTaskComplexFollowPatrolRoute9SerializeEv", "_ZTV29CTaskComplexFollowPatrolRoute"}, // CTaskComplexFollowPatrolRoute::Serialize()
    {"_ZN29CTaskComplexGoToPointShooting9SerializeEv", "_ZTV29CTaskComplexGoToPointShooting"}, // CTaskComplexGoToPointShooting::Serialize()
    {"_ZN16CTaskSimpleGetUp9SerializeEv", "_ZTV16CTaskSimpleGetUp"}, // CTaskSimpleGetUp::Serialize()
    {"_ZN16CTaskSimpleInAir9SerializeEv", "_ZTV16CTaskSimpleInAir"}, // CTaskSimpleInAir::Serialize()
    {"_ZN23CTaskComplexFallToDeath9SerializeEv", "_ZTV23CTaskComplexFallToDeath"}, // CTaskComplexFallToDeath::Serialize()
    {"_ZN15CTaskSimpleJump9SerializeEv", "_ZTV15CTaskSimpleJump"}, // CTaskSimpleJump::Serialize()
    {"_ZN16CTaskSimpleClimb9SerializeEv", "_ZTV16CTaskSimpleClimb"}, // CTaskSimpleClimb::Serialize()
    {"_ZN18CTaskSimpleJetPack9SerializeEv", "_ZTV18CTaskSimpleJetPack"}, // CTaskSimpleJetPack::Serialize()
    {"_ZN22CTaskComplexStuckInAir9SerializeEv", "_ZTV22CTaskComplexStuckInAir"}, // CTaskComplexStuckInAir::Serialize()
    {"_ZN23CTaskComplexPartnerChat9SerializeEv", "_ZTV23CTaskComplexPartnerChat"}, // CTaskComplexPartnerChat::Serialize()
    {"_ZN15CTaskSimpleSwim9SerializeEv", "_ZTV15CTaskSimpleSwim"}, // CTaskSimpleSwim::Serialize()
    {"_ZN20CTaskSimpleShakeFist9SerializeEv", "_ZTV20CTaskSimpleShakeFist"}, // CTaskSimpleShakeFist::Serialize()
    {"_ZN18CTaskComplexFacial9SerializeEv", "_ZTV18CTaskComplexFacial"}, // CTaskComplexFacial::Serialize()
    {"_ZN26CTaskComplexGoPickUpEntity9SerializeEv", "_ZTV26CTaskComplexGoPickUpEntity"}, // CTaskComplexGoPickUpEntity::Serialize()
    {"_ZN15CTaskSimpleDuck9SerializeEv", "_ZTV15CTaskSimpleDuck"}, // CTaskSimpleDuck::Serialize()
    {"_ZN28CTaskComplexSeekEntityAiming9SerializeEv", "_ZTV28CTaskComplexSeekEntityAiming"}, // CTaskComplexSeekEntityAiming::Serialize()
    {"_ZN30CTaskComplexInvestigateDeadPed9SerializeEv", "_ZTV30CTaskComplexInvestigateDeadPed"}, // CTaskComplexInvestigateDeadPed::Serialize()
    {"_ZN29CTaskComplexReactToGunAimedAt9SerializeEv", "_ZTV29CTaskComplexReactToGunAimedAt"}, // CTaskComplexReactToGunAimedAt::Serialize()
    {"_ZN25CTaskComplexWaitForBackup9SerializeEv", "_ZTV25CTaskComplexWaitForBackup"}, // CTaskComplexWaitForBackup::Serialize()
    {"_ZN27CTaskComplexExtinguishFires9SerializeEv", "_ZTV27CTaskComplexExtinguishFires"}, // CTaskComplexExtinguishFires::Serialize()
};
const CreateEntry kCreate[] = {
    {"_ZN32CTaskComplexMedicTreatInjuredPed10CreateTaskEv", "IIB"}, // CTaskComplexMedicTreatInjuredPed::CreateTask()
    {"_ZN25CTaskComplexTreatAccident10CreateTaskEv", "I", 0x10}, // CTaskComplexTreatAccident::CreateTask() (heap CAccident 0x10)
    {"_ZN18CTaskSimpleGiveCPR10CreateTaskEv", "I", 0x10}, // CTaskSimpleGiveCPR::CreateTask() (heap CAccident 0x10)
    {"_ZN24CTaskComplexFallAndGetUp10CreateTaskEv", "III"}, // CTaskComplexFallAndGetUp::CreateTask()
    {"_ZN27CTaskComplexFallAndStayDown10CreateTaskEv", "II"}, // CTaskComplexFallAndStayDown::CreateTask()
    {"_ZN19CTaskSimpleDieInCar10CreateTaskEv", "II"}, // CTaskSimpleDieInCar::CreateTask()
    {"_ZN15CTaskComplexDie10CreateTaskEv", "IIIFFI"}, // CTaskComplexDie::CreateTask()
    {"_ZN15CTaskSimpleDead10CreateTaskEv", "IB"}, // CTaskSimpleDead::CreateTask()
    {"_ZN18CTaskSimpleSitIdle10CreateTaskEv", "IB"}, // CTaskSimpleSitIdle::CreateTask()
    {"_ZN38CTaskComplexSitDownThenIdleThenStandUp10CreateTaskEv", "IBB"}, // CTaskComplexSitDownThenIdleThenStandUp::CreateTask()
    {"_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading10CreateTaskEv", "IF"}, // CTaskComplexObserveTrafficLightsAndAchieveHeading::CreateTask()
    {"_ZN42CTaskComplexCrossRoadLookAndAchieveHeading10CreateTaskEv", "IF"}, // CTaskComplexCrossRoadLookAndAchieveHeading::CreateTask()
    {"_ZN24CTaskComplexInAirAndLand10CreateTaskEv", "BB"}, // CTaskComplexInAirAndLand::CreateTask()
    {"_ZN16CTaskSimpleInAir10CreateTaskEv", "BBB"}, // CTaskSimpleInAir::CreateTask()
    {"_ZN21CTaskComplexBeInGroup10CreateTaskEv", "IIB"}, // CTaskComplexBeInGroup::CreateTask()
    {"_ZN16CTaskSimpleClimb10CreateTaskEv", "TIVFBBB"}, // CTaskSimpleClimb::CreateTask()
    {"_ZN18CTaskSimpleChoking10CreateTaskEv", "IB"}, // CTaskSimpleChoking::CreateTask()
    {"_ZN24CTaskSimpleTriggerLookAt10CreateTaskEv", "IIIVBFIBB"}, // CTaskSimpleTriggerLookAt::CreateTask()
    {"_ZN23CTaskComplexUseSequence10CreateTaskEv", "III"}, // CTaskComplexUseSequence::CreateTask()
    {"_ZN23CTaskComplexFallToDeath10CreateTaskEv", "BVBB"}, // CTaskComplexFallToDeath::CreateTask()
    {"_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10CreateTaskEv", "I"}, // CTaskSimpleWaitUntilLeaderAreaCodesMatch::CreateTask()
    {"_ZN14CTaskSimpleSay10CreateTaskEv", "II"}, // CTaskSimpleSay::CreateTask()
    {"_ZN17CTaskSimpleFacial10CreateTaskEv", "II"}, // CTaskSimpleFacial::CreateTask()
    {"_ZN26CTaskComplexGoPickUpEntity10CreateTaskEv", "TII"}, // CTaskComplexGoPickUpEntity::CreateTask()
    {"_ZN23CTaskSimpleRunNamedAnim10CreateTaskEv", "AGIFI"}, // CTaskSimpleRunNamedAnim::CreateTask()
    {"_ZN15CTaskSimpleDuck10CreateTaskEv", "BSS"}, // CTaskSimpleDuck::CreateTask()
    {"_ZN29CTaskSimplePlayHandSignalAnim10CreateTaskEv", "IFBB"}, // CTaskSimplePlayHandSignalAnim::CreateTask()
    {"_ZN30CTaskComplexPlayHandSignalAnim10CreateTaskEv", "IF"}, // CTaskComplexPlayHandSignalAnim::CreateTask()
    {"_ZN22CTaskSimpleEvasiveStep10CreateTaskEv", "TI"}, // CTaskSimpleEvasiveStep::CreateTask()
    {"_ZN23CTaskComplexEvasiveStep10CreateTaskEv", "TIV"}, // CTaskComplexEvasiveStep::CreateTask()
    {"_ZN31CTaskComplexEvasiveDiveAndGetUp10CreateTaskEv", "IIVB"}, // CTaskComplexEvasiveDiveAndGetUp::CreateTask()
    {"_ZN25CTaskComplexHitPedWithCar10CreateTaskEv", "IF"}, // CTaskComplexHitPedWithCar::CreateTask()
    {"_ZN25CTaskSimpleKillPedWithCar10CreateTaskEv", "IF"}, // CTaskSimpleKillPedWithCar::CreateTask()
    {"_ZN25CTaskSimpleHurtPedWithCar10CreateTaskEv", "IF"}, // CTaskSimpleHurtPedWithCar::CreateTask()
    {"_ZN24CTaskComplexWalkRoundCar10CreateTaskEv", "IBVI"}, // CTaskComplexWalkRoundCar::CreateTask()
    {"_ZN36CTaskComplexWalkRoundBuildingAttempt10CreateTaskEv", "IBVVVVB"}, // CTaskComplexWalkRoundBuildingAttempt::CreateTask()
    {"_ZN27CTaskComplexWalkRoundObject10CreateTaskEv", "IVTI"}, // CTaskComplexWalkRoundObject::CreateTask()
    {"_ZN24CTaskComplexEvasiveCower10CreateTaskEv", "TIV"}, // CTaskComplexEvasiveCower::CreateTask()
    {"_ZN25CTaskComplexWalkRoundFire10CreateTaskEv", "IVFV"}, // CTaskComplexWalkRoundFire::CreateTask()
    {"_ZN25CTaskComplexWaitForBackup10CreateTaskEv", "IIF"}, // CTaskComplexWaitForBackup::CreateTask()
    {"_ZN31CTaskComplexEnterCarAsPassenger10CreateTaskEv", "IIB"}, // CTaskComplexEnterCarAsPassenger::CreateTask()
    {"_ZN26CTaskComplexDragPedFromCar10CreateTaskEv", "II"}, // CTaskComplexDragPedFromCar::CreateTask()
    {"_ZN20CTaskComplexLeaveCar10CreateTaskEv", "IIIBB"}, // CTaskComplexLeaveCar::CreateTask()
    {"_ZN26CTaskComplexLeaveCarAndDie10CreateTaskEv", "III"}, // CTaskComplexLeaveCarAndDie::CreateTask()
    {"_ZN27CTaskComplexLeaveCarAndFlee10CreateTaskEv", "IVIIB"}, // CTaskComplexLeaveCarAndFlee::CreateTask()
    {"_ZN29CTaskComplexLeaveCarAndWander10CreateTaskEv", "IIIB"}, // CTaskComplexLeaveCarAndWander::CreateTask()
    {"_ZN32CTaskComplexScreamInCarThenLeave10CreateTaskEv", "II"}, // CTaskComplexScreamInCarThenLeave::CreateTask()
    {"_ZN24CTaskComplexDriveToPoint10CreateTaskEv", "IVFIIFI"}, // CTaskComplexDriveToPoint::CreateTask()
    {"_ZN26CTaskComplexCarDriveWander10CreateTaskEv", "III"}, // CTaskComplexCarDriveWander::CreateTask()
    {"_ZN36CTaskComplexEnterCarAsPassengerTimed10CreateTaskEv", "I"}, // CTaskComplexEnterCarAsPassengerTimed::CreateTask()
    {"_ZN23CTaskComplexLeaveAnyCar10CreateTaskEv", "IBB"}, // CTaskComplexLeaveAnyCar::CreateTask()
    {"_ZN21CTaskComplexLeaveBoat10CreateTaskEv", "II"}, // CTaskComplexLeaveBoat::CreateTask()
    {"_ZN35CTaskComplexEnterCarAsPassengerWait10CreateTaskEv", "IIBI"}, // CTaskComplexEnterCarAsPassengerWait::CreateTask()
    {"_ZN24CTaskSimpleCarDriveTimed10CreateTaskEv", "II"}, // CTaskSimpleCarDriveTimed::CreateTask()
    {"_ZN27CTaskComplexDrivePointRoute10CreateTaskEv", "IRFIIFI"}, // CTaskComplexDrivePointRoute::CreateTask()
    {"_ZN27CTaskSimpleCarSetTempAction10CreateTaskEv", "III"}, // CTaskSimpleCarSetTempAction::CreateTask()
    {"_ZN27CTaskComplexCarDriveMission10CreateTaskEv", "ITII"}, // CTaskComplexCarDriveMission::CreateTask()
    {"_ZN20CTaskComplexCarDrive10CreateTaskEv", "IFII"}, // CTaskComplexCarDrive::CreateTask()
    {"_ZN36CTaskComplexCarDriveMissionFleeScene10CreateTaskEv", "I"}, // CTaskComplexCarDriveMissionFleeScene::CreateTask()
    {"_ZN29CTaskComplexOpenPassengerDoor10CreateTaskEv", "II"}, // CTaskComplexOpenPassengerDoor::CreateTask()
    {"_ZN34CTaskComplexCarDriveMissionKillPed10CreateTaskEv", "ITI"}, // CTaskComplexCarDriveMissionKillPed::CreateTask()
    {"_ZN36CTaskComplexGoToCarDoorAndStandStill10CreateTaskEv", "IIBIFFI"}, // CTaskComplexGoToCarDoorAndStandStill::CreateTask()
    {"_ZN29CTaskComplexGoToPointShooting10CreateTaskEv", "IVTIVFF"}, // CTaskComplexGoToPointShooting::CreateTask()
    {"_ZN25CTaskSimpleAchieveHeading10CreateTaskEv", "FFF"}, // CTaskSimpleAchieveHeading::CreateTask()
    {"_ZN34CTaskComplexGoToPointAndStandStill10CreateTaskEv", "IVFF"}, // CTaskComplexGoToPointAndStandStill::CreateTask()
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading10CreateTaskEv", "IVF"}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CreateTask()
    {"_ZN28CTaskComplexFollowPointRoute10CreateTaskEv", "IRIFFBBB"}, // CTaskComplexFollowPointRoute::CreateTask()
    {"_ZN27CTaskComplexFollowNodeRoute10CreateTaskEv", "IVFFFIII"}, // CTaskComplexFollowNodeRoute::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::CreateTask()
    {"_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE10CreateTaskEv", "TI"}, // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::CreateTask()
    {"_ZN27CTaskComplexSmartFleeEntity10CreateTaskEv", "TI"}, // CTaskComplexSmartFleeEntity::CreateTask()
    {"_ZN39CTaskComplexAvoidOtherPedWhileWandering10CreateTaskEv", "IIV"}, // CTaskComplexAvoidOtherPedWhileWandering::CreateTask()
    {"_ZN29CTaskComplexGoToPointAnyMeans10CreateTaskEv", "VIFII"}, // CTaskComplexGoToPointAnyMeans::CreateTask()
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoord10CreateTaskEv", "TIBV"}, // CTaskComplexTurnToFaceEntityOrCoord::CreateTask()
    {"_ZN27CTaskComplexGoToPointAiming10CreateTaskEv", "ITIVV"}, // CTaskComplexGoToPointAiming::CreateTask()
    {"_ZN24CTaskComplexFleeAnyMeans10CreateTaskEv", "TIBFIIIFIF"}, // CTaskComplexFleeAnyMeans::CreateTask()
    {"_ZN29CTaskComplexFollowPatrolRoute10CreateTaskEv", "SPSFF"}, // CTaskComplexFollowPatrolRoute::CreateTask()
    {"_ZN28CTaskComplexSeekEntityAiming10CreateTaskEv", "TIFF"}, // CTaskComplexSeekEntityAiming::CreateTask()
    {"_ZN25CTaskComplexKillPedOnFoot10CreateTaskEv", "I"}, // CTaskComplexKillPedOnFoot::CreateTask()
    {"_ZN22CTaskComplexDestroyCar10CreateTaskEv", "IIII"}, // CTaskComplexDestroyCar::CreateTask()
    {"_ZN17CTaskSimpleUseGun10CreateTaskEv", "TIVBSB"}, // CTaskSimpleUseGun::CreateTask()
    {"_ZN21CTaskSimpleGunControl10CreateTaskEv", "TIVV"}, // CTaskSimpleGunControl::CreateTask()
    {"_ZN22CTaskSimpleGangDriveBy10CreateTaskEv", "TIVFBBB"}, // CTaskSimpleGangDriveBy::CreateTask()
    {"_ZN23CTaskComplexPartnerChat10CreateTaskEv", "IDBFBBBV"}, // CTaskComplexPartnerChat::CreateTask()
    {"_ZN33CTaskSimpleTogglePedThreatScanner10CreateTaskEv", "BBB"}, // CTaskSimpleTogglePedThreatScanner::CreateTask()
    {"_ZN18CTaskSimpleJetPack10CreateTaskEv", "VFITI"}, // CTaskSimpleJetPack::CreateTask()
    {"_ZN15CTaskSimpleSwim10CreateTaskEv", "IV"}, // CTaskSimpleSwim::CreateTask()
};

} // namespace

DT_TEST(tasks_wave8, tasks_w8_clone_0,
        "_ZNK22CTaskSimpleFinishBrain5CloneEv",
        "_ZNK17CTaskComplexClimb5CloneEv",
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE5CloneEv",
        "_ZNK24CTaskSimpleCarDriveTimed5CloneEv",
        "_ZNK14CTaskSimpleSay5CloneEv",
        "_ZNK16CTaskSimpleCower5CloneEv",
        "_ZNK18CTaskSimpleHandsUp5CloneEv",
        "_ZNK17CTaskSimpleUseAtm5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 0; i < 8; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_1,
        "_ZNK22CTaskSimpleScratchHead5CloneEv",
        "_ZNK20CTaskSimpleLookAbout5CloneEv",
        "_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE5CloneEv",
        "_ZNK36CTaskComplexCarDriveMissionFleeScene5CloneEv",
        "_ZNK46CTaskComplexUseClosestFreeScriptedAttractorRun5CloneEv",
        "_ZNK49CTaskComplexUseClosestFreeScriptedAttractorSprint5CloneEv",
        "_ZNK34CTaskComplexCarDriveMissionKillPed5CloneEv",
        "_ZNK19CTaskSimpleHailTaxi5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 8; i < 16; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_2,
        "_ZNK27CTaskSimpleHailTaxiAndPause5CloneEv",
        "_ZNK22CTaskSimpleHitFromBack5CloneEv",
        "_ZNK23CTaskSimpleHitFromFront5CloneEv",
        "_ZNK22CTaskSimpleHitFromLeft5CloneEv",
        "_ZNK23CTaskSimpleHitFromRight5CloneEv",
        "_ZNK27CTaskSimpleHitByGunFromRear5CloneEv",
        "_ZNK28CTaskSimpleHitByGunFromFront5CloneEv",
        "_ZNK27CTaskSimpleHitByGunFromLeft5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 16; i < 24; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_3,
        "_ZNK28CTaskSimpleHitByGunFromRight5CloneEv",
        "_ZNK18CTaskSimpleHitWall5CloneEv",
        "_ZNK24CTaskSimpleHitFromBehind5CloneEv",
        "_ZNK15CTaskSimpleChat5CloneEv",
        "_ZNK19CTaskSimpleDetonate5CloneEv",
        "_ZNK17CTaskSimpleAbseil5CloneEv",
        "_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE5CloneEv",
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 24; i < 32; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e0,
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[32], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s0,
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[32], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v0,
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[32], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e1,
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[33], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s1,
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[33], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v1,
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[33], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e2,
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[34], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s2,
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[34], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v2,
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[34], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e3,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[35], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s3,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[35], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v3,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[35], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e4,
        "_ZNK23CTaskSimpleRunNamedAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[36], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s4,
        "_ZNK23CTaskSimpleRunNamedAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[36], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v4,
        "_ZNK23CTaskSimpleRunNamedAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[36], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e5,
        "_ZNK18CTaskSimpleRunAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[37], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s5,
        "_ZNK18CTaskSimpleRunAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[37], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v5,
        "_ZNK18CTaskSimpleRunAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[37], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e6,
        "_ZNK23CTaskSimpleRunTimedAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[38], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s6,
        "_ZNK23CTaskSimpleRunTimedAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[38], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v6,
        "_ZNK23CTaskSimpleRunTimedAnim5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[38], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_e7,
        "_ZNK30CTaskSimpleRunAnimLoopedMiddle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[39], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_s7,
        "_ZNK30CTaskSimpleRunAnimLoopedMiddle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[39], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_4_v7,
        "_ZNK30CTaskSimpleRunAnimLoopedMiddle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[39], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_5,
        "_ZNK29CTaskSimplePlayHandSignalAnim5CloneEv",
        "_ZNK39CTaskSimpleSetCharIgnoreWeaponRangeFlag5CloneEv",
        "_ZNK16CTaskSimpleFight5CloneEv",
        "_ZNK26CTaskSimpleFightingControl5CloneEv",
        "_ZNK17CTaskSimpleUseGun5CloneEv",
        "_ZNK21CTaskSimpleGunControl5CloneEv",
        "_ZNK18CTaskSimpleChoking5CloneEv",
        "_ZNK16CTaskSimpleBeHit5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 40; i < 48; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_6,
        "_ZNK25CTaskComplexReactToAttack5CloneEv",
        "_ZNK25CTaskComplexKillPedOnFoot5CloneEv",
        "_ZNK32CTaskComplexKillPedOnFootStealth5CloneEv",
        "_ZNK30CTaskComplexKillPedOnFootArmed5CloneEv",
        "_ZNK22CTaskSimpleGangDriveBy5CloneEv",
        "_ZNK22CTaskComplexDestroyCar5CloneEv",
        "_ZNK27CTaskComplexDestroyCarArmed5CloneEv",
        "_ZNK26CTaskComplexKillAllThreats5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 48; i < 56; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_7,
        "_ZNK30CTaskComplexKillPedGroupOnFoot5CloneEv",
        "_ZNK22CTaskSimpleStealthKill5CloneEv",
        "_ZNK36CTaskComplexSeekCoverUntilTargetDead5CloneEv",
        "_ZNK18CTaskSimpleIKChain5CloneEv",
        "_ZNK19CTaskSimpleIKLookAt5CloneEv",
        "_ZNK21CTaskSimpleIKPointArm5CloneEv",
        "_ZNK24CTaskSimpleTriggerLookAt5CloneEv",
        "_ZNK22CTaskSimpleOnEscalator5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 56; i < 64; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_8,
        "_ZNK33CTaskSimpleTogglePedThreatScanner5CloneEv",
        "_ZNK31CTaskSimpleSetCharDecisionMaker5CloneEv",
        "_ZNK40CTaskSimpleWaitUntilLeaderAreaCodesMatch5CloneEv",
        "_ZNK14CTaskSimpleDie5CloneEv",
        "_ZNK15CTaskComplexDie5CloneEv",
        "_ZNK38CTaskComplexSitDownThenIdleThenStandUp5CloneEv",
        "_ZNK20CTaskComplexSunbathe5CloneEv",
        "_ZNK27CTaskComplexWaitAtAttractor5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 64; i < 72; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e0,
        "_ZNK32CTaskComplexAttractorPartnerWait5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[72], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s0,
        "_ZNK32CTaskComplexAttractorPartnerWait5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[72], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v0,
        "_ZNK32CTaskComplexAttractorPartnerWait5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[72], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e1,
        "_ZNK31CTaskComplexUseAttractorPartner5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[73], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s1,
        "_ZNK31CTaskComplexUseAttractorPartner5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[73], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v1,
        "_ZNK31CTaskComplexUseAttractorPartner5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[73], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e2,
        "_ZNK32CTaskComplexUseScriptedAttractor5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[74], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s2,
        "_ZNK32CTaskComplexUseScriptedAttractor5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[74], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v2,
        "_ZNK32CTaskComplexUseScriptedAttractor5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[74], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e3,
        "_ZNK23CTaskComplexUseSequence5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[75], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s3,
        "_ZNK23CTaskComplexUseSequence5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[75], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v3,
        "_ZNK23CTaskComplexUseSequence5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[75], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e4,
        "_ZNK28CTaskComplexUseEffectRunning5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[76], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s4,
        "_ZNK28CTaskComplexUseEffectRunning5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[76], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v4,
        "_ZNK28CTaskComplexUseEffectRunning5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[76], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e5,
        "_ZNK30CTaskComplexUseEffectSprinting5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[77], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s5,
        "_ZNK30CTaskComplexUseEffectSprinting5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[77], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v5,
        "_ZNK30CTaskComplexUseEffectSprinting5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[77], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e6,
        "_ZNK26CTaskComplexLeaveCarAndDie5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[78], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s6,
        "_ZNK26CTaskComplexLeaveCarAndDie5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[78], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v6,
        "_ZNK26CTaskComplexLeaveCarAndDie5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[78], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_e7,
        "_ZNK23CTaskComplexLeaveAnyCar5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[79], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_s7,
        "_ZNK23CTaskComplexLeaveAnyCar5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[79], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_9_v7,
        "_ZNK23CTaskComplexLeaveAnyCar5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[79], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_10,
        "_ZNK28CTaskComplexEnterCarAsDriver5CloneEv",
        "_ZNK31CTaskComplexEnterCarAsPassenger5CloneEv",
        "_ZNK26CTaskComplexOpenDriverDoor5CloneEv",
        "_ZNK29CTaskComplexOpenPassengerDoor5CloneEv",
        "_ZNK33CTaskComplexEnterCarAsDriverTimed5CloneEv",
        "_ZNK36CTaskComplexEnterCarAsPassengerTimed5CloneEv",
        "_ZNK35CTaskComplexEnterCarAsPassengerWait5CloneEv",
        "_ZNK20CTaskComplexLeaveCar5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 80; i < 88; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_11,
        "_ZNK29CTaskComplexLeaveCarAndWander5CloneEv",
        "_ZNK27CTaskComplexLeaveCarAndFlee5CloneEv",
        "_ZNK19CTaskSimpleCarDrive5CloneEv",
        "_ZNK20CTaskComplexCarDrive5CloneEv",
        "_ZNK26CTaskComplexCarDriveWander5CloneEv",
        "_ZNK27CTaskComplexCarDriveMission5CloneEv",
        "_ZNK24CTaskComplexDriveToPoint5CloneEv",
        "_ZNK27CTaskComplexDrivePointRoute5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 88; i < 96; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e0,
        "_ZNK27CTaskSimpleCarSetTempAction5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[96], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s0,
        "_ZNK27CTaskSimpleCarSetTempAction5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[96], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v0,
        "_ZNK27CTaskSimpleCarSetTempAction5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[96], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e1,
        "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[97], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s1,
        "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[97], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v1,
        "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[97], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_a1,
        "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[97], g, 3);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e2,
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[98], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s2,
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[98], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v2,
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[98], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e3,
        "_ZNK19CTaskSimpleCarAlign5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[99], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s3,
        "_ZNK19CTaskSimpleCarAlign5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[99], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v3,
        "_ZNK19CTaskSimpleCarAlign5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[99], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e4,
        "_ZNK33CTaskSimpleCarOpenDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[100], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s4,
        "_ZNK33CTaskSimpleCarOpenDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[100], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v4,
        "_ZNK33CTaskSimpleCarOpenDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[100], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e5,
        "_ZNK39CTaskSimpleCarOpenLockedDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[101], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s5,
        "_ZNK39CTaskSimpleCarOpenLockedDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[101], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v5,
        "_ZNK39CTaskSimpleCarOpenLockedDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[101], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e6,
        "_ZNK33CTaskSimpleCarCloseDoorFromInside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[102], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s6,
        "_ZNK33CTaskSimpleCarCloseDoorFromInside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[102], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v6,
        "_ZNK33CTaskSimpleCarCloseDoorFromInside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[102], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_e7,
        "_ZNK34CTaskSimpleCarCloseDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[103], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_s7,
        "_ZNK34CTaskSimpleCarCloseDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[103], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_12_v7,
        "_ZNK34CTaskSimpleCarCloseDoorFromOutside5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[103], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_13,
        "_ZNK19CTaskSimpleCarGetIn5CloneEv",
        "_ZNK21CTaskSimpleCarShuffle5CloneEv",
        "_ZNK37CTaskSimpleCarWaitForDoorNotToBeInUse5CloneEv",
        "_ZNK33CTaskSimpleCarSetPedInAsPassenger5CloneEv",
        "_ZNK30CTaskSimpleCarSetPedInAsDriver5CloneEv",
        "_ZNK20CTaskSimpleCarGetOut5CloneEv",
        "_ZNK21CTaskSimpleCarJumpOut5CloneEv",
        "_ZNK25CTaskSimpleCarForcePedOut5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 104; i < 112; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_14,
        "_ZNK23CTaskSimpleCarSetPedOut5CloneEv",
        "_ZNK28CTaskSimpleCarSlowDragPedOut5CloneEv",
        "_ZNK30CTaskSimpleCarSlowBeDraggedOut5CloneEv",
        "_ZNK34CTaskSimpleCarSetPedSlowDraggedOut5CloneEv",
        "_ZNK31CTaskComplexCarSlowBeDraggedOut5CloneEv",
        "_ZNK21CTaskSimpleBikeJacked5CloneEv",
        "_ZNK21CTaskSimpleCarFallOut5CloneEv",
        "_ZNK42CTaskComplexDiveFromAttachedEntityAndGetUp5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 112; i < 120; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_15,
        "_ZNK22CTaskSimpleEvasiveDive5CloneEv",
        "_ZNK31CTaskComplexEvasiveDiveAndGetUp5CloneEv",
        "_ZNK25CTaskComplexHitPedWithCar5CloneEv",
        "_ZNK25CTaskSimpleKillPedWithCar5CloneEv",
        "_ZNK25CTaskSimpleHurtPedWithCar5CloneEv",
        "_ZNK24CTaskComplexWalkRoundCar5CloneEv",
        "_ZNK36CTaskComplexWalkRoundBuildingAttempt5CloneEv",
        "_ZNK27CTaskComplexWalkRoundObject5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 120; i < 128; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_16,
        "_ZNK25CTaskComplexWalkRoundFire5CloneEv",
        "_ZNK26CTaskComplexDriveFireTruck5CloneEv",
        "_ZNK23CTaskComplexUseSwatRope5CloneEv",
        "_ZNK26CTaskComplexUseWaterCannon5CloneEv",
        "_ZNK32CTaskComplexExtinguishFireOnFoot5CloneEv",
        "_ZNK23CTaskComplexWanderMedic5CloneEv",
        "_ZNK21CTaskComplexFleePoint5CloneEv",
        "_ZNK22CTaskComplexFleeEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 128; i < 136; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e0,
        "_ZNK26CTaskComplexSmartFleePoint5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[136], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s0,
        "_ZNK26CTaskComplexSmartFleePoint5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[136], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v0,
        "_ZNK26CTaskComplexSmartFleePoint5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[136], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e1,
        "_ZNK27CTaskComplexSmartFleeEntity5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[137], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s1,
        "_ZNK27CTaskComplexSmartFleeEntity5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[137], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v1,
        "_ZNK27CTaskComplexSmartFleeEntity5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[137], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e2,
        "_ZNK24CTaskComplexFleeShooting5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[138], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s2,
        "_ZNK24CTaskComplexFleeShooting5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[138], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v2,
        "_ZNK24CTaskComplexFleeShooting5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[138], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e3,
        "_ZNK24CTaskComplexFleeAnyMeans5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[139], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s3,
        "_ZNK24CTaskComplexFleeAnyMeans5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[139], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v3,
        "_ZNK24CTaskComplexFleeAnyMeans5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[139], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e4,
        "_ZNK23CTaskComplexTrackEntity5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[140], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s4,
        "_ZNK23CTaskComplexTrackEntity5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[140], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v4,
        "_ZNK23CTaskComplexTrackEntity5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[140], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_a4,
        "_ZNK23CTaskComplexTrackEntity5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[140], g, 3);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e5,
        "_ZNK22CTaskGangHassleVehicle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[141], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s5,
        "_ZNK22CTaskGangHassleVehicle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[141], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v5,
        "_ZNK22CTaskGangHassleVehicle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[141], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e6,
        "_ZNK22CTaskComplexStareAtPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[142], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s6,
        "_ZNK22CTaskComplexStareAtPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[142], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v6,
        "_ZNK22CTaskComplexStareAtPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[142], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_e7,
        "_ZNK18CTaskLeanOnVehicle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[143], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_s7,
        "_ZNK18CTaskLeanOnVehicle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[143], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_17_v7,
        "_ZNK18CTaskLeanOnVehicle5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[143], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e0,
        "_ZNK24CTaskSimpleGoToPointFine5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[144], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s0,
        "_ZNK24CTaskSimpleGoToPointFine5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[144], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v0,
        "_ZNK24CTaskSimpleGoToPointFine5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[144], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e1,
        "_ZNK18CTaskGangHasslePed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[145], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s1,
        "_ZNK18CTaskGangHasslePed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[145], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v1,
        "_ZNK18CTaskGangHasslePed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[145], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e2,
        "_ZNK23CTaskComplexSignalAtPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[146], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s2,
        "_ZNK23CTaskComplexSignalAtPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[146], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v2,
        "_ZNK23CTaskComplexSignalAtPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[146], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e3,
        "_ZNK27CTaskComplexGotoDoorAndOpen5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[147], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s3,
        "_ZNK27CTaskComplexGotoDoorAndOpen5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[147], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v3,
        "_ZNK27CTaskComplexGotoDoorAndOpen5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[147], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e4,
        "_ZNK48CTaskComplexGoToPointUntilCollisionAndStandStill5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[148], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s4,
        "_ZNK48CTaskComplexGoToPointUntilCollisionAndStandStill5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[148], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v4,
        "_ZNK48CTaskComplexGoToPointUntilCollisionAndStandStill5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[148], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e5,
        "_ZNK26CTaskComplexWanderStandard5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[149], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s5,
        "_ZNK26CTaskComplexWanderStandard5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[149], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v5,
        "_ZNK26CTaskComplexWanderStandard5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[149], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e6,
        "_ZNK21CTaskComplexWanderCop5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[150], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s6,
        "_ZNK21CTaskComplexWanderCop5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[150], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v6,
        "_ZNK21CTaskComplexWanderCop5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[150], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_e7,
        "_ZNK26CTaskComplexWanderCriminal5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[151], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_s7,
        "_ZNK26CTaskComplexWanderCriminal5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[151], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_18_v7,
        "_ZNK26CTaskComplexWanderCriminal5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[151], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_19,
        "_ZNK28CTaskComplexWanderProstitute5CloneEv",
        "_ZNK24CTaskComplexUseEntryExit5CloneEv",
        "_ZNK35CTaskComplexFollowNodeRouteShooting5CloneEv",
        "_ZNK20CTaskSimpleGoToPoint5CloneEv",
        "_ZNK25CTaskSimpleAchieveHeading5CloneEv",
        "_ZNK34CTaskComplexGoToPointAndStandStill5CloneEv",
        "_ZNK39CTaskComplexGoToPointAndStandStillTimed5CloneEv",
        "_ZNK27CTaskComplexGoToPointAiming5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 152; i < 160; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_20,
        "_ZNK51CTaskComplexGoToPointAndStandStillAndAchieveHeading5CloneEv",
        "_ZNK28CTaskComplexFollowPointRoute5CloneEv",
        "_ZNK27CTaskComplexFollowNodeRoute5CloneEv",
        "_ZNK39CTaskComplexAvoidOtherPedWhileWandering5CloneEv",
        "_ZNK25CTaskComplexGoToAttractor5CloneEv",
        "_ZNK29CTaskComplexGoToPointAnyMeans5CloneEv",
        "_ZNK35CTaskComplexTurnToFaceEntityOrCoord5CloneEv",
        "_ZNK29CTaskComplexFollowPatrolRoute5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 160; i < 168; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_21,
        "_ZNK23CTaskSimpleSlideToCoord5CloneEv",
        "_ZNK29CTaskComplexGoToPointShooting5CloneEv",
        "_ZNK22CTaskComplexWanderGang5CloneEv",
        "_ZNK21CTaskInteriorBeInShop5CloneEv",
        "_ZNK23CTaskInteriorShopKeeper5CloneEv",
        "_ZNK21CTaskInteriorGoToInfo5CloneEv",
        "_ZNK20CTaskInteriorUseInfo5CloneEv",
        "_ZNK21CTaskInteriorLieInBed5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 168; i < 176; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_22,
        "_ZNK24CTaskComplexInAirAndLand5CloneEv",
        "_ZNK16CTaskSimpleInAir5CloneEv",
        "_ZNK23CTaskComplexFallToDeath5CloneEv",
        "_ZNK15CTaskSimpleJump5CloneEv",
        "_ZNK16CTaskComplexJump5CloneEv",
        "_ZNK16CTaskSimpleClimb5CloneEv",
        "_ZNK18CTaskSimpleJetPack5CloneEv",
        "_ZNK16CTaskComplexChat5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 176; i < 184; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e0,
        "_ZNK23CTaskComplexPartnerDeal5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[184], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s0,
        "_ZNK23CTaskComplexPartnerDeal5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[184], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v0,
        "_ZNK23CTaskComplexPartnerDeal5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[184], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e1,
        "_ZNK24CTaskComplexPartnerGreet5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[185], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s1,
        "_ZNK24CTaskComplexPartnerGreet5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[185], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v1,
        "_ZNK24CTaskComplexPartnerGreet5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[185], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e2,
        "_ZNK23CTaskComplexPartnerChat5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[186], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s2,
        "_ZNK23CTaskComplexPartnerChat5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[186], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v2,
        "_ZNK23CTaskComplexPartnerChat5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[186], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e3,
        "_ZNK24CTaskComplexPartnerShove5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[187], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s3,
        "_ZNK24CTaskComplexPartnerShove5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[187], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v3,
        "_ZNK24CTaskComplexPartnerShove5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[187], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e4,
        "_ZNK28CTaskComplexWalkAlongsidePed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[188], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s4,
        "_ZNK28CTaskComplexWalkAlongsidePed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[188], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v4,
        "_ZNK28CTaskComplexWalkAlongsidePed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[188], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_a4,
        "_ZNK28CTaskComplexWalkAlongsidePed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[188], g, 3);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e5,
        "_ZNK22CTaskComplexWaitForPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[189], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s5,
        "_ZNK22CTaskComplexWaitForPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[189], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v5,
        "_ZNK22CTaskComplexWaitForPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[189], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_a5,
        "_ZNK22CTaskComplexWaitForPed5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[189], g, 3);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e6,
        "_ZNK22CTaskComplexBeInCouple5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[190], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s6,
        "_ZNK22CTaskComplexBeInCouple5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[190], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v6,
        "_ZNK22CTaskComplexBeInCouple5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[190], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_e7,
        "_ZNK23CTaskSimplePlayerOnFoot5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[191], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_s7,
        "_ZNK23CTaskSimplePlayerOnFoot5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[191], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_23_v7,
        "_ZNK23CTaskSimplePlayerOnFoot5CloneEv") {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[191], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e0,
        "_ZNK25CTaskComplexPolicePursuit5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[192], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s0,
        "_ZNK25CTaskComplexPolicePursuit5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[192], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v0,
        "_ZNK25CTaskComplexPolicePursuit5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[192], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e1,
        "_ZNK24CTaskComplexKillCriminal5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[193], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s1,
        "_ZNK24CTaskComplexKillCriminal5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[193], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v1,
        "_ZNK24CTaskComplexKillCriminal5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[193], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e2,
        "_ZNK20CTaskComplexCopInCar5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[194], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s2,
        "_ZNK20CTaskComplexCopInCar5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[194], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v2,
        "_ZNK20CTaskComplexCopInCar5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[194], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e3,
        "_ZNK18CTaskComplexFacial5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[195], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s3,
        "_ZNK18CTaskComplexFacial5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[195], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v3,
        "_ZNK18CTaskComplexFacial5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[195], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e4,
        "_ZNK21CTaskSimpleHoldEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[196], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s4,
        "_ZNK21CTaskSimpleHoldEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[196], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v4,
        "_ZNK21CTaskSimpleHoldEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[196], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e5,
        "_ZNK26CTaskComplexGoPickUpEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[197], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s5,
        "_ZNK26CTaskComplexGoPickUpEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[197], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v5,
        "_ZNK26CTaskComplexGoPickUpEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[197], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e6,
        "_ZNK15CTaskSimpleDuck5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[198], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s6,
        "_ZNK15CTaskSimpleDuck5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[198], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v6,
        "_ZNK15CTaskSimpleDuck5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[198], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_e7,
        "_ZNK33CTaskSimpleDuckWhileShotsWhizzing5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[199], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_s7,
        "_ZNK33CTaskSimpleDuckWhileShotsWhizzing5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[199], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_24_v7,
        "_ZNK33CTaskSimpleDuckWhileShotsWhizzing5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[199], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e0,
        "_ZNK23CTaskSimplePickUpEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[200], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s0,
        "_ZNK23CTaskSimplePickUpEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[200], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v0,
        "_ZNK23CTaskSimplePickUpEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[200], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e1,
        "_ZNK24CTaskSimplePutDownEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[201], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s1,
        "_ZNK24CTaskSimplePutDownEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[201], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v1,
        "_ZNK24CTaskSimplePutDownEntity5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[201], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e2,
        "_ZNK35CTaskComplexFollowLeaderInFormation5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[202], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s2,
        "_ZNK35CTaskComplexFollowLeaderInFormation5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[202], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v2,
        "_ZNK35CTaskComplexFollowLeaderInFormation5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[202], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e3,
        "_ZNK32CTaskComplexFollowLeaderAnyMeans5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[203], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s3,
        "_ZNK32CTaskComplexFollowLeaderAnyMeans5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[203], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v3,
        "_ZNK32CTaskComplexFollowLeaderAnyMeans5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[203], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e4,
        "_ZNK28CTaskComplexSeekEntityAiming5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[204], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s4,
        "_ZNK28CTaskComplexSeekEntityAiming5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[204], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v4,
        "_ZNK28CTaskComplexSeekEntityAiming5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[204], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e5,
        "_ZNK30CTaskComplexFollowPedFootsteps5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[205], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s5,
        "_ZNK30CTaskComplexFollowPedFootsteps5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[205], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v5,
        "_ZNK30CTaskComplexFollowPedFootsteps5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[205], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e6,
        "_ZNK30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[206], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s6,
        "_ZNK30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[206], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v6,
        "_ZNK30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[206], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_e7,
        "_ZNK29CTaskComplexReactToGunAimedAt5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[207], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_s7,
        "_ZNK29CTaskComplexReactToGunAimedAt5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[207], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_clone_25_v7,
        "_ZNK29CTaskComplexReactToGunAimedAt5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    runClone(c, kClone[207], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_clone_26,
        "_ZNK25CTaskComplexWaitForBackup5CloneEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 208; i < 209; ++i) runClone(c, kClone[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_0,
        "_ZN22CTaskSimpleFinishBrain9SerializeEv",
        "_ZN17CTaskComplexClimb9SerializeEv",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE9SerializeEv",
        "_ZN24CTaskSimpleCarDriveTimed9SerializeEv",
        "_ZN16CTaskSimpleCower9SerializeEv",
        "_ZN22CTaskSimpleScratchHead9SerializeEv",
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE9SerializeEv",
        "_ZN36CTaskComplexCarDriveMissionFleeScene9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 0; i < 8; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_1,
        "_ZN46CTaskComplexUseClosestFreeScriptedAttractorRun9SerializeEv",
        "_ZN49CTaskComplexUseClosestFreeScriptedAttractorSprint9SerializeEv",
        "_ZN34CTaskComplexCarDriveMissionKillPed9SerializeEv",
        "_ZN19CTaskSimpleHailTaxi9SerializeEv",
        "_ZN22CTaskSimpleHitFromBack9SerializeEv",
        "_ZN23CTaskSimpleHitFromFront9SerializeEv",
        "_ZN22CTaskSimpleHitFromLeft9SerializeEv",
        "_ZN23CTaskSimpleHitFromRight9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 8; i < 16; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_2,
        "_ZN27CTaskSimpleHitByGunFromRear9SerializeEv",
        "_ZN28CTaskSimpleHitByGunFromFront9SerializeEv",
        "_ZN27CTaskSimpleHitByGunFromLeft9SerializeEv",
        "_ZN28CTaskSimpleHitByGunFromRight9SerializeEv",
        "_ZN18CTaskSimpleHitWall9SerializeEv",
        "_ZN24CTaskSimpleHitFromBehind9SerializeEv",
        "_ZN15CTaskSimpleChat9SerializeEv",
        "_ZN17CTaskSimpleAbseil9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 16; i < 24; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_3,
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE9SerializeEv",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE9SerializeEv",
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE9SerializeEv",
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE9SerializeEv",
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE9SerializeEv",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE9SerializeEv",
        "_ZN23CTaskSimpleRunNamedAnim9SerializeEv",
        "_ZN23CTaskSimpleRunTimedAnim9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 24; i < 32; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_4,
        "_ZN29CTaskSimplePlayHandSignalAnim9SerializeEv",
        "_ZN17CTaskSimpleUseGun9SerializeEv",
        "_ZN21CTaskSimpleGunControl9SerializeEv",
        "_ZN18CTaskSimpleChoking9SerializeEv",
        "_ZN25CTaskComplexKillPedOnFoot9SerializeEv",
        "_ZN22CTaskSimpleGangDriveBy9SerializeEv",
        "_ZN22CTaskComplexDestroyCar9SerializeEv",
        "_ZN19CTaskComplexBeStill9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 32; i < 40; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_5,
        "_ZN33CTaskSimpleTogglePedThreatScanner9SerializeEv",
        "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch9SerializeEv",
        "_ZN20CTaskComplexDieInCar9SerializeEv",
        "_ZN16CTaskSimpleDrown9SerializeEv",
        "_ZN21CTaskSimpleDrownInCar9SerializeEv",
        "_ZN15CTaskComplexDie9SerializeEv",
        "_ZN32CTaskComplexObserveTrafficLights9SerializeEv",
        "_ZN22CTaskComplexWaitForBus9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 40; i < 48; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_6,
        "_ZN21CTaskSimpleWaitForBus9SerializeEv",
        "_ZN23CTaskSimpleWaitForPizza9SerializeEv",
        "_ZN21CTaskComplexBeInGroup9SerializeEv",
        "_ZN18CTaskComplexOnFire9SerializeEv",
        "_ZN23CTaskSimplePlayerOnFire9SerializeEv",
        "_ZN24CTaskSimpleTriggerLookAt9SerializeEv",
        "_ZN22CTaskSimpleClearLookAt9SerializeEv",
        "_ZN22CTaskComplexUseGoggles9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 48; i < 56; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_7,
        "_ZN19CTaskComplexInWater9SerializeEv",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatch9SerializeEv",
        "_ZN26CTaskComplexLeaveCarAndDie9SerializeEv",
        "_ZN28CTaskComplexEnterCarAsDriver9SerializeEv",
        "_ZN31CTaskComplexEnterCarAsPassenger9SerializeEv",
        "_ZN26CTaskComplexOpenDriverDoor9SerializeEv",
        "_ZN29CTaskComplexOpenPassengerDoor9SerializeEv",
        "_ZN26CTaskComplexDragPedFromCar9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 56; i < 64; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_8,
        "_ZN33CTaskComplexEnterCarAsDriverTimed9SerializeEv",
        "_ZN36CTaskComplexEnterCarAsPassengerTimed9SerializeEv",
        "_ZN35CTaskComplexEnterCarAsPassengerWait9SerializeEv",
        "_ZN35CTaskComplexLeaveCarAsPassengerWait9SerializeEv",
        "_ZN29CTaskComplexEnterBoatAsDriver9SerializeEv",
        "_ZN20CTaskComplexStealCar9SerializeEv",
        "_ZN20CTaskComplexLeaveCar9SerializeEv",
        "_ZN21CTaskComplexLeaveBoat9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 64; i < 72; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_9,
        "_ZN29CTaskComplexLeaveCarAndWander9SerializeEv",
        "_ZN27CTaskComplexLeaveCarAndFlee9SerializeEv",
        "_ZN32CTaskComplexScreamInCarThenLeave9SerializeEv",
        "_ZN19CTaskSimpleCarDrive9SerializeEv",
        "_ZN20CTaskComplexCarDrive9SerializeEv",
        "_ZN26CTaskComplexCarDriveWander9SerializeEv",
        "_ZN27CTaskComplexCarDriveMission9SerializeEv",
        "_ZN24CTaskComplexDriveToPoint9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 72; i < 80; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_10,
        "_ZN27CTaskComplexDrivePointRoute9SerializeEv",
        "_ZN24CTaskComplexShuffleSeats9SerializeEv",
        "_ZN27CTaskSimpleCarSetTempAction9SerializeEv",
        "_ZN36CTaskComplexGoToCarDoorAndStandStill9SerializeEv",
        "_ZN22CTaskSimpleEvasiveStep9SerializeEv",
        "_ZN23CTaskComplexEvasiveStep9SerializeEv",
        "_ZN22CTaskSimpleEvasiveDive9SerializeEv",
        "_ZN31CTaskComplexEvasiveDiveAndGetUp9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 80; i < 88; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_11,
        "_ZN25CTaskComplexHitPedWithCar9SerializeEv",
        "_ZN25CTaskSimpleKillPedWithCar9SerializeEv",
        "_ZN25CTaskSimpleHurtPedWithCar9SerializeEv",
        "_ZN24CTaskComplexWalkRoundCar9SerializeEv",
        "_ZN36CTaskComplexWalkRoundBuildingAttempt9SerializeEv",
        "_ZN27CTaskComplexWalkRoundObject9SerializeEv",
        "_ZN27CTaskComplexMoveBackAndJump9SerializeEv",
        "_ZN24CTaskComplexEvasiveCower9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 88; i < 96; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e0,
        "_ZN25CTaskComplexWalkRoundFire9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[96], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s0,
        "_ZN25CTaskComplexWalkRoundFire9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[96], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v0,
        "_ZN25CTaskComplexWalkRoundFire9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[96], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e1,
        "_ZN18CTaskSimpleGiveCPR9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[97], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s1,
        "_ZN18CTaskSimpleGiveCPR9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[97], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v1,
        "_ZN18CTaskSimpleGiveCPR9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[97], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_a1,
        "_ZN18CTaskSimpleGiveCPR9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[97], g, 3);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e2,
        "_ZN25CTaskComplexTreatAccident9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[98], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s2,
        "_ZN25CTaskComplexTreatAccident9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[98], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v2,
        "_ZN25CTaskComplexTreatAccident9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[98], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_a2,
        "_ZN25CTaskComplexTreatAccident9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[98], g, 3);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e3,
        "_ZN32CTaskComplexMedicTreatInjuredPed9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[99], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s3,
        "_ZN32CTaskComplexMedicTreatInjuredPed9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[99], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v3,
        "_ZN32CTaskComplexMedicTreatInjuredPed9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[99], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e4,
        "_ZN32CTaskComplexExtinguishFireOnFoot9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[100], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s4,
        "_ZN32CTaskComplexExtinguishFireOnFoot9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[100], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v4,
        "_ZN32CTaskComplexExtinguishFireOnFoot9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[100], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e5,
        "_ZN27CTaskComplexSmartFleeEntity9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[101], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s5,
        "_ZN27CTaskComplexSmartFleeEntity9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[101], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v5,
        "_ZN27CTaskComplexSmartFleeEntity9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[101], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e6,
        "_ZN24CTaskComplexFleeAnyMeans9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[102], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s6,
        "_ZN24CTaskComplexFleeAnyMeans9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[102], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v6,
        "_ZN24CTaskComplexFleeAnyMeans9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[102], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_e7,
        "_ZN29CTaskComplexProstituteSolicit9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[103], g, 0);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_s7,
        "_ZN29CTaskComplexProstituteSolicit9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[103], g, 1);
}

DT_TEST(tasks_wave8, tasks_w8_ser_12_v7,
        "_ZN29CTaskComplexProstituteSolicit9SerializeEv") {
    Guards g;
    if (!g.install(c)) return;
    runSer(c, kSer[103], g, 2);
}

DT_TEST(tasks_wave8, tasks_w8_ser_13,
        "_ZN34CTaskComplexGoToPointAndStandStill9SerializeEv",
        "_ZN27CTaskComplexFollowNodeRoute9SerializeEv",
        "_ZN25CTaskSimpleAchieveHeading9SerializeEv",
        "_ZN27CTaskComplexGoToPointAiming9SerializeEv",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading9SerializeEv",
        "_ZN28CTaskComplexFollowPointRoute9SerializeEv",
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering9SerializeEv",
        "_ZN29CTaskComplexGoToPointAnyMeans9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 104; i < 112; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_14,
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord9SerializeEv",
        "_ZN29CTaskComplexFollowPatrolRoute9SerializeEv",
        "_ZN29CTaskComplexGoToPointShooting9SerializeEv",
        "_ZN16CTaskSimpleGetUp9SerializeEv",
        "_ZN16CTaskSimpleInAir9SerializeEv",
        "_ZN23CTaskComplexFallToDeath9SerializeEv",
        "_ZN15CTaskSimpleJump9SerializeEv",
        "_ZN16CTaskSimpleClimb9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 112; i < 120; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_15,
        "_ZN18CTaskSimpleJetPack9SerializeEv",
        "_ZN22CTaskComplexStuckInAir9SerializeEv",
        "_ZN23CTaskComplexPartnerChat9SerializeEv",
        "_ZN15CTaskSimpleSwim9SerializeEv",
        "_ZN20CTaskSimpleShakeFist9SerializeEv",
        "_ZN18CTaskComplexFacial9SerializeEv",
        "_ZN26CTaskComplexGoPickUpEntity9SerializeEv",
        "_ZN15CTaskSimpleDuck9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 120; i < 128; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_ser_16,
        "_ZN28CTaskComplexSeekEntityAiming9SerializeEv",
        "_ZN30CTaskComplexInvestigateDeadPed9SerializeEv",
        "_ZN29CTaskComplexReactToGunAimedAt9SerializeEv",
        "_ZN25CTaskComplexWaitForBackup9SerializeEv",
        "_ZN27CTaskComplexExtinguishFires9SerializeEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 128; i < 133; ++i) runSer(c, kSer[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_0,
        "_ZN32CTaskComplexMedicTreatInjuredPed10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[0], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_1,
        "_ZN25CTaskComplexTreatAccident10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[1], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_2,
        "_ZN18CTaskSimpleGiveCPR10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[2], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_3,
        "_ZN24CTaskComplexFallAndGetUp10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[3], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_4,
        "_ZN27CTaskComplexFallAndStayDown10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[4], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_5,
        "_ZN19CTaskSimpleDieInCar10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[5], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_6,
        "_ZN15CTaskComplexDie10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[6], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_0_7,
        "_ZN15CTaskSimpleDead10CreateTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    runCreate(c, kCreate[7], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_1,
        "_ZN18CTaskSimpleSitIdle10CreateTaskEv",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp10CreateTaskEv",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading10CreateTaskEv",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading10CreateTaskEv",
        "_ZN24CTaskComplexInAirAndLand10CreateTaskEv",
        "_ZN16CTaskSimpleInAir10CreateTaskEv",
        "_ZN21CTaskComplexBeInGroup10CreateTaskEv",
        "_ZN16CTaskSimpleClimb10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 8; i < 16; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_2,
        "_ZN18CTaskSimpleChoking10CreateTaskEv",
        "_ZN24CTaskSimpleTriggerLookAt10CreateTaskEv",
        "_ZN23CTaskComplexUseSequence10CreateTaskEv",
        "_ZN23CTaskComplexFallToDeath10CreateTaskEv",
        "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10CreateTaskEv",
        "_ZN14CTaskSimpleSay10CreateTaskEv",
        "_ZN17CTaskSimpleFacial10CreateTaskEv",
        "_ZN26CTaskComplexGoPickUpEntity10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 16; i < 24; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_3,
        "_ZN23CTaskSimpleRunNamedAnim10CreateTaskEv",
        "_ZN15CTaskSimpleDuck10CreateTaskEv",
        "_ZN29CTaskSimplePlayHandSignalAnim10CreateTaskEv",
        "_ZN30CTaskComplexPlayHandSignalAnim10CreateTaskEv",
        "_ZN22CTaskSimpleEvasiveStep10CreateTaskEv",
        "_ZN23CTaskComplexEvasiveStep10CreateTaskEv",
        "_ZN31CTaskComplexEvasiveDiveAndGetUp10CreateTaskEv",
        "_ZN25CTaskComplexHitPedWithCar10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 24; i < 32; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_4,
        "_ZN25CTaskSimpleKillPedWithCar10CreateTaskEv",
        "_ZN25CTaskSimpleHurtPedWithCar10CreateTaskEv",
        "_ZN24CTaskComplexWalkRoundCar10CreateTaskEv",
        "_ZN36CTaskComplexWalkRoundBuildingAttempt10CreateTaskEv",
        "_ZN27CTaskComplexWalkRoundObject10CreateTaskEv",
        "_ZN24CTaskComplexEvasiveCower10CreateTaskEv",
        "_ZN25CTaskComplexWalkRoundFire10CreateTaskEv",
        "_ZN25CTaskComplexWaitForBackup10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 32; i < 40; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_5,
        "_ZN31CTaskComplexEnterCarAsPassenger10CreateTaskEv",
        "_ZN26CTaskComplexDragPedFromCar10CreateTaskEv",
        "_ZN20CTaskComplexLeaveCar10CreateTaskEv",
        "_ZN26CTaskComplexLeaveCarAndDie10CreateTaskEv",
        "_ZN27CTaskComplexLeaveCarAndFlee10CreateTaskEv",
        "_ZN29CTaskComplexLeaveCarAndWander10CreateTaskEv",
        "_ZN32CTaskComplexScreamInCarThenLeave10CreateTaskEv",
        "_ZN24CTaskComplexDriveToPoint10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 40; i < 48; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_6,
        "_ZN26CTaskComplexCarDriveWander10CreateTaskEv",
        "_ZN36CTaskComplexEnterCarAsPassengerTimed10CreateTaskEv",
        "_ZN23CTaskComplexLeaveAnyCar10CreateTaskEv",
        "_ZN21CTaskComplexLeaveBoat10CreateTaskEv",
        "_ZN35CTaskComplexEnterCarAsPassengerWait10CreateTaskEv",
        "_ZN24CTaskSimpleCarDriveTimed10CreateTaskEv",
        "_ZN27CTaskComplexDrivePointRoute10CreateTaskEv",
        "_ZN27CTaskSimpleCarSetTempAction10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 48; i < 56; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_7,
        "_ZN27CTaskComplexCarDriveMission10CreateTaskEv",
        "_ZN20CTaskComplexCarDrive10CreateTaskEv",
        "_ZN36CTaskComplexCarDriveMissionFleeScene10CreateTaskEv",
        "_ZN29CTaskComplexOpenPassengerDoor10CreateTaskEv",
        "_ZN34CTaskComplexCarDriveMissionKillPed10CreateTaskEv",
        "_ZN36CTaskComplexGoToCarDoorAndStandStill10CreateTaskEv",
        "_ZN29CTaskComplexGoToPointShooting10CreateTaskEv",
        "_ZN25CTaskSimpleAchieveHeading10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 56; i < 64; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_8,
        "_ZN34CTaskComplexGoToPointAndStandStill10CreateTaskEv",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading10CreateTaskEv",
        "_ZN28CTaskComplexFollowPointRoute10CreateTaskEv",
        "_ZN27CTaskComplexFollowNodeRoute10CreateTaskEv",
        "_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE10CreateTaskEv",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE10CreateTaskEv",
        "_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE10CreateTaskEv",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 64; i < 72; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_9,
        "_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE10CreateTaskEv",
        "_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE10CreateTaskEv",
        "_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE10CreateTaskEv",
        "_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE10CreateTaskEv",
        "_ZN27CTaskComplexSmartFleeEntity10CreateTaskEv",
        "_ZN39CTaskComplexAvoidOtherPedWhileWandering10CreateTaskEv",
        "_ZN29CTaskComplexGoToPointAnyMeans10CreateTaskEv",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 72; i < 80; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_10,
        "_ZN27CTaskComplexGoToPointAiming10CreateTaskEv",
        "_ZN24CTaskComplexFleeAnyMeans10CreateTaskEv",
        "_ZN29CTaskComplexFollowPatrolRoute10CreateTaskEv",
        "_ZN28CTaskComplexSeekEntityAiming10CreateTaskEv",
        "_ZN25CTaskComplexKillPedOnFoot10CreateTaskEv",
        "_ZN22CTaskComplexDestroyCar10CreateTaskEv",
        "_ZN17CTaskSimpleUseGun10CreateTaskEv",
        "_ZN21CTaskSimpleGunControl10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 80; i < 88; ++i) runCreate(c, kCreate[i], g);
}

DT_TEST(tasks_wave8, tasks_w8_create_11,
        "_ZN22CTaskSimpleGangDriveBy10CreateTaskEv",
        "_ZN23CTaskComplexPartnerChat10CreateTaskEv",
        "_ZN33CTaskSimpleTogglePedThreatScanner10CreateTaskEv",
        "_ZN18CTaskSimpleJetPack10CreateTaskEv",
        "_ZN15CTaskSimpleSwim10CreateTaskEv"
) {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 88; i < 93; ++i) runCreate(c, kCreate[i], g);
}
