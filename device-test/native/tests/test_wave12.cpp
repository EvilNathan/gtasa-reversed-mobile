// Differential A/B wave 12: Ped core family -- CPed (122),
// CPlayerPed (65), CPedIntelligence (54), CPopulation (44),
// CPedGroupIntelligence (32) and CGroupEventHandler (32):
// 349 symbols in 44 cases of <=8.
//
// Why this group: at HEAD 53f56c9 (verified 8,715/18,265)
// Tasks is exhausted (16 uncovered, all documented traps /
// global-array dtors) and 8,904 ledger symbols have no
// DT_TEST coverage. RenderWare (1,713) and Library/CRT
// (1,478) still have no coherent isolated 300+ slice
// (waves 8-11: TU-statics, emu/RQ GL state, libpng/OpenAL/
// OSWrapper splits). Core/Math (729) is split across
// camera/file-loader/world/renderer/fire/player-info self
// types with no single fixture; HUD/UI (686) needs GL +
// texture/font state; Audio (631) needs device state. Ped
// (718 by ledger count; wave 11 said 716) is the largest
// remaining group sharing one fixture family -- the
// ped/entity/intelligence/pool/player fixture proven in
// waves 6-11 -- and its six largest classes are this file.
// The other 367 uncovered Ped symbols (geometry analyser,
// clothes, attractors, scanners, population cycle, ...)
// stay for a later wave.
//
// NOT covered here (2 symbols, stay `reversed`): CPed and
// CPlayerPed D0 deleting dtors -- self is a fixture buffer,
// not a ped-pool slot, so operator delete(this) would
// compute a wild pool index (same exclusion as wave 11).
// D1/D2 dtors and all C1/C2 ctors ARE called.
//
// Strategy: wave 11 fixture generalised. Self is seeded
// per class kind (Entry.selfKind): ped-like (curated CPed
// state, real class vtable planted per side, embedded
// audio-entity/IK vtable lanes generic, anim frames ->
// aux frame, weapon slots fist/ammo, cover point -> aux),
// intelligence (m_pPed, task-manager primary = recording
// subtask, sense ranges), group intelligence (m_pPedGroup
// -> group fixture, task-pair arrays seeded), or none for
// the 91 statics (static-ness and float returns from the
// source/game/Peds headers, matched by parameter count).
// Group argument is a seeded CPedGroup (leader in
// membership[7], follower on odd iters, embedded group
// intelligence with seeded pairs). Globals that these
// bodies read are reset per side before every call and
// snapshot-compared after it: TheCamera/AudioEngine/Pads
// (shared original-only if the reversed side does not
// define them), CPedGroups::ms_groups (group 0 seeded
// with the fixture ped as leader), CPopulation statics
// (header initial values, loaded-car groups 0xFF),
// CPed gun-flash/LOS statics, ms_iDesiredMoveState;
// resolution is optional per global (missing = zero
// snapshot both sides). Plus the wave 11 pools /
// CWorld::Players[0] / CTimer / model-info / assoc-group
// / save-work-buffer seeding, rand() reseeded per side.
// Generic ABI driver as wave 11 (x-args first, s-lanes
// last; widest here 9 x-args, 7 s-lanes); pointer args by
// type (ped/entity/group/event/task/pair/clump/aux),
// operator delete gets shared-pool slot 0, scalars small
// (0..2 / bool alternating) so weapon/ped-type/model/
// player indices stay in domain, floats position-like.
// The 21 render/process-control/population-generation
// entries are ordered last so a GL/world-state crash
// there blocks only their own cases. Return, recording-
// subtask calls, self (class-size window), ped, entity,
// intelligence, group, event, aux, matrix, clump, assoc
// groups, pool storage/flags/freeIndex, reference nodes
// and the global snapshots are compared with pointer
// lanes normalised; ctor/void returns are not compared
// (wave 11 triage: void return register is garbage).
//
// Honest scope: null-pointer branches are not exercised;
// ped/group/intelligence state beyond the seeded offsets
// is zero, so speech/weapon/anim/streaming/world helpers
// run their empty-state gates, not live game state;
// globals defined only in the original and not in the
// reset list are shared between sides, so a body mutating
// one can make the second side see mutated state --
// recorded as a failure for triage, not hidden.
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
    alignas(1024) unsigned char objBuf[0x2000]; // self, seeded per class kind
    alignas(1024) unsigned char eventBuf[0x400];
    alignas(1024) unsigned char subBuf[0xA8];
    alignas(1024) unsigned char intelBuf[0x500];
    alignas(1024) unsigned char auxBuf[0x2000];
    alignas(1024) unsigned char groupBuf[0x600];
    unsigned char globSnap[0x8000];
    alignas(1024) unsigned char matBuf[0x80];
    alignas(1024) unsigned char clumpBuf[0x400];
    alignas(16) unsigned char assocGroups[256 * 0x20];
    Pool shared[12]{};
    unsigned char sharedFlags[12][64];
    struct RefNode { void* next; void* ref; };
    RefNode nodes[64];
    unsigned char workBuf[0x1000];
};

struct GlobDef { const char* sym; int size; int seed; };
const GlobDef kGlobs[] = {
    {"TheCamera", 0xDB0, 10},
    {"AudioEngine", 0x2F50, 0},
    {"Pads", 0x2B0, 0},
    {"_ZN10CPedGroups9ms_groupsE", 0x2500, 11},
    {"_ZN11CPopulation20PedDensityMultiplierE", 0x4, 1},
    {"_ZN11CPopulation23m_AllRandomPedsThisTypeE", 0x4, 2},
    {"_ZN11CPopulation20MaxNumberOfPedsInUseE", 0x4, 3},
    {"_ZN11CPopulation25NumberOfPedsInUseInteriorE", 0x4, 4},
    {"_ZN11CPopulation18m_TranslationArrayE", 0x18C, 0},
    {"_ZN11CPopulation14ms_nNumCivMaleE", 0x4, 0},
    {"_ZN11CPopulation16ms_nNumCivFemaleE", 0x4, 0},
    {"_ZN11CPopulation10ms_nNumCopE", 0x4, 0},
    {"_ZN11CPopulation16ms_nNumEmergencyE", 0x4, 0},
    {"_ZN11CPopulation11ms_nNumGangE", 0x28, 0},
    {"_ZN11CPopulation14ms_nNumDealersE", 0x4, 0},
    {"_ZN11CPopulation25ms_nTotalCarPassengerPedsE", 0x4, 0},
    {"_ZN11CPopulation16ms_nTotalCivPedsE", 0x4, 0},
    {"_ZN11CPopulation17ms_nTotalGangPedsE", 0x4, 0},
    {"_ZN11CPopulation13ms_nTotalPedsE", 0x4, 0},
    {"_ZN11CPopulation20ms_nTotalMissionPedsE", 0x4, 0},
    {"_ZN11CPopulation24m_CountDownToPedsAtStartE", 0x1, 0},
    {"_ZN11CPopulation13m_bIsHospitalE", 0x1, 0},
    {"_ZN11CPopulation30m_bDontCreateRandomGangMembersE", 0x1, 0},
    {"_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE", 0x1, 0},
    {"_ZN11CPopulation23m_bDontCreateRandomCopsE", 0x1, 0},
    {"_ZN11CPopulation23m_bMoreCarsAndFewerPedsE", 0x1, 0},
    {"_ZN11CPopulation19RegenerationPoint_aE", 0xC, 12},
    {"_ZN11CPopulation19RegenerationPoint_bE", 0xC, 12},
    {"_ZN11CPopulation17RegenerationFrontE", 0xC, 12},
    {"_ZN11CPopulation22bZoneChangeHasHappenedE", 0x1, 0},
    {"_ZN11CPopulation16bInPoliceStationE", 0x1, 0},
    {"_ZN11CPopulation16NumMiamiViceCopsE", 0x4, 0},
    {"_ZN11CPopulation16CurrentWorldZoneE", 0x4, 0},
    {"_ZN11CPopulation11m_PedGroupsE", 0x95A, 0},
    {"_ZN11CPopulation11m_CarGroupsE", 0x61C, 0},
    {"_ZN11CPopulation17m_nNumPedsInGroupE", 0x72, 0},
    {"_ZN11CPopulation17m_nNumCarsInGroupE", 0x44, 0},
    {"_ZN11CPopulation16m_LoadedGangCarsE", 0x1FA, 14},
    {"_ZN11CPopulation23m_AppropriateLoadedCarsE", 0x2E, 14},
    {"_ZN11CPopulation25m_InAppropriateLoadedCarsE", 0x2E, 14},
    {"_ZN11CPopulation13m_LoadedBoatsE", 0x2E, 14},
    {"_ZN4CPed21m_sGunFlashBlendStartE", 0x2, 6},
    {"_ZN4CPed23m_sGunFlashBlendOutRateE", 0x2, 7},
    {"_ZN4CPed24nCloseBlockedLosWaitTimeE", 0x4, 8},
    {"_ZN4CPed22nFarBlockedLosWaitTimeE", 0x4, 9},
    {"_ZN16CPedIntelligence20ms_iDesiredMoveStateE", 0x4, 5},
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
    // Reset-and-snapshot globals (see header). A global the
    // reversed side does not define falls back to the
    // original's storage (shared); reset before each side
    // keeps the snapshot comparison valid either way.
    struct GlobSlot { unsigned char* po = nullptr;
                      unsigned char* pr = nullptr; int off = 0; };
    GlobSlot globs[64];
    int globBytes = 0;
    unsigned char globSavedO[0x8000];
    unsigned char globSavedR[0x8000];
    void installGlobals(dt::Ctx& c) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            GlobSlot& g = globs[i];
            g.po = c.orig<unsigned char*>(kGlobs[i].sym);
            g.pr = c.rev<unsigned char*>(kGlobs[i].sym);
            if (!g.po) g.po = g.pr;
            if (!g.pr) g.pr = g.po;
            g.off = globBytes;
            globBytes += (kGlobs[i].size + 7) & ~7;
            if (g.po) std::memcpy(globSavedO + g.off, g.po, kGlobs[i].size);
            if (g.pr) std::memcpy(globSavedR + g.off, g.pr, kGlobs[i].size);
        }
    }
    void seedGlobals(bool origSide, int iter, Side& s) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (!p) continue;
            std::memset(p, 0, kGlobs[i].size);
            switch (kGlobs[i].seed) {
            case 1: put<float>(p, 0, 1.0f); break;
            case 2: put<int>(p, 0, -1); break;
            case 3: put<int>(p, 0, 25); break;
            case 4: put<int>(p, 0, 40); break;
            case 5: put<int>(p, 0, 6); break;
            case 6: put<uint16_t>(p, 0, 10000); break;
            case 7: put<uint16_t>(p, 0, 10); break;
            case 8: put<int>(p, 0, 1500); break;
            case 9: put<int>(p, 0, 3000); break;
            case 10: // TheCamera: identity matrix + pos at +0x970
                put<float>(p, 0x970, 1.0f);
                put<float>(p, 0x984, 1.0f);
                put<float>(p, 0x998, 1.0f);
                put<float>(p, 0x9A0, 10.0f + iter);
                put<float>(p, 0x9A4, 21.0f);
                put<float>(p, 0x9A8, 3.0f);
                break;
            case 11: { // CPedGroups::ms_groups[0]: leader = fixture ped
                put<void*>(p, 0, s.pedBuf);
                p[8] = static_cast<unsigned char>(iter & 1);
                put<void*>(p, 0x10, p);        // membership m_pPedGroup
                if (iter & 1) put<void*>(p, 0x18, s.pedBuf); // follower
                put<void*>(p, 0x18 + 7 * 8, s.pedBuf);       // leader
                put<float>(p, 0x58, 60.0f);    // m_fMaxSeparation
                put<void*>(p, 0x60, p);        // intelligence m_pPedGroup
                break;
            }
            case 12:
                put<float>(p, 0, 10.0f + iter);
                put<float>(p, 4, 20.0f);
                put<float>(p, 8, 3.0f);
                break;
            case 14: std::memset(p, 0xFF, kGlobs[i].size); break;
            default: break;
            }
        }
    }
    void snapshotGlobals(bool origSide) {
        unsigned char* snap = origSide ? o.globSnap : r.globSnap;
        std::memset(snap, 0, sizeof o.globSnap);
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (p) std::memcpy(snap + globs[i].off, p, kGlobs[i].size);
        }
    }
    void restoreGlobals() {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (globs[i].po)
                std::memcpy(globs[i].po, globSavedO + globs[i].off,
                            kGlobs[i].size);
            if (globs[i].pr && globs[i].pr != globs[i].po)
                std::memcpy(globs[i].pr, globSavedR + globs[i].off,
                            kGlobs[i].size);
        }
    }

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
        installGlobals(c);
        return ok;
    }

    static void seedSide(Side& s, int iter, int selfKind) {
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
        put<void*>(s.intelBuf, 0x20, s.subBuf); // task mgr primary
        put<void*>(s.intelBuf, 0x60, s.pedBuf); // task mgr m_pPed
        put<int>(s.intelBuf, 0x160, iter);      // decision maker type
        put<int>(s.intelBuf, 0x170, 3);         // max friends to inform
        put<float>(s.intelBuf, 0x178, 30.0f);   // follow threshold
        put<void*>(s.intelBuf, 0x428, s.entBuf); // interesting entity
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
        // Wave 12 aux seeds: frame data (identity), cover/
        // wanted/clothes/pad/weapon object, task pairs,
        // player data (sprint/breath/group/wanted/clothes).
        put<void*>(s.auxBuf, 0x800, g_genericVtable);
        put<float>(s.auxBuf, 0x800, 1.0f);
        put<float>(s.auxBuf, 0x814, 1.0f);
        put<float>(s.auxBuf, 0x828, 1.0f);
        put<float>(s.auxBuf, 0x830, 10.0f + iter);
        put<float>(s.auxBuf, 0x834, 20.0f);
        put<float>(s.auxBuf, 0x838, 3.0f);
        put<void*>(s.auxBuf, 0xC00, g_genericVtable);
        put<void*>(s.auxBuf, 0xC80, g_genericVtable);
        for (int j = 0; j < 8; ++j) {
            unsigned char* pair = s.auxBuf + 0xD00 + j * 0x20;
            put<void*>(pair, 0, s.pedBuf);
            put<void*>(pair, 8, s.subBuf);
            put<int>(pair, 0x10, j);
            put<int>(pair, 0x14, j);
            pair[0x18] = static_cast<unsigned char>(iter & 1);
        }
        put<void*>(s.auxBuf, 0x1000, s.auxBuf + 0xC00); // m_Wanted
        put<void*>(s.auxBuf, 0x1008, s.auxBuf + 0xC80); // m_pClothes
        put<void*>(s.auxBuf, 0x1010, s.pedBuf);         // arresting officer
        put<float>(s.auxBuf, 0x1024, 50.0f);            // sprint energy
        put<void*>(s.auxBuf, 0x1040, s.entBuf);         // danger car
        put<float>(s.auxBuf, 0x1058, 100.0f);           // breath
        put<void*>(s.auxBuf, 0x1078, s.clumpBuf);       // special atomic
        // Ped state seeder (arg ped and ped-like self).
        auto seedPed = [&](unsigned char* buf, float dx) {
            std::memset(buf, 0, 0x1000);
            put<void*>(buf, 0, g_genericVtable);
            put<float>(buf, 0x08, p + dx);
            put<float>(buf, 0x0C, p + 10.0f + dx);
            put<float>(buf, 0x10, 3.0f);
            put<float>(buf, 0x14, 0.5f);
            put<void*>(buf, 0x18, s.matBuf);
            put<void*>(buf, 0x20, s.clumpBuf); // m_pRwObject
            put<int16_t>(buf, 0x32, 1);        // model index
            buf[0x5A] = 3;                     // entity type: ped
            put<float>(buf, 0xB0, 70.0f);      // mass
            // Embedded audio entities + IK: generic vtable lanes.
            put<void*>(buf, 0x198, g_genericVtable);
            put<void*>(buf, 0x340, g_genericVtable);
            put<void*>(buf, 0x470, g_genericVtable);
            put<void*>(buf, 0x678, g_genericVtable);
            put<void*>(buf, 0x538, s.intelBuf);       // intelligence
            put<void*>(buf, 0x540, s.auxBuf + 0x1000); // player data
            buf[0x548] = static_cast<unsigned char>(iter == 1 ? 2 : 1);
            if (iter == 1 || iter == 3)
                buf[0x585] = 1; // in-vehicle flag byte
            for (int j = 0; j < 19; ++j)
                put<void*>(buf, 0x598 + j * 8, s.auxBuf + 0x800);
            put<void*>(buf, 0x650, s.clumpBuf);       // weapon clump
            put<void*>(buf, 0x658, s.auxBuf + 0x800); // flash frame
            put<void*>(buf, 0x660, s.clumpBuf);       // goggles clump
            put<void*>(buf, 0x668, s.auxBuf + 0xC40); // goggles effect
            put<float>(buf, 0x6AC, 100.0f); // health
            put<float>(buf, 0x6B0, 100.0f); // max health
            put<float>(buf, 0x6C4, 0.5f);   // current heading
            put<float>(buf, 0x6C8, 0.5f);   // desired heading
            put<void*>(buf, 0x6D8, s.entBuf); // ground physical
            put<void*>(buf, 0x6F8, s.entBuf); // standing on
            put<void*>(buf, 0x708, s.entBuf); // my vehicle
            put<int>(buf, 0x720, iter == 2 ? 5 : 0); // ped type
            put<void*>(buf, 0x728, s.auxBuf + 0x400); // ped stats
            for (int j = 0; j < 13; ++j) { // weapon slots: fist + ammo
                put<int>(buf, 0x730 + j * 0x20 + 8, 100);
                put<int>(buf, 0x730 + j * 0x20 + 12, 100);
            }
            put<void*>(buf, 0x8E0, s.entBuf); // lock-on target
            put<void*>(buf, 0x8E8, s.entBuf); // magnetize target
            put<void*>(buf, 0x910, s.entBuf); // look entity
            put<float>(buf, 0x918, 0.5f);     // look heading
            put<void*>(buf, 0x940, s.entBuf); // last damage entity
            put<void*>(buf, 0x968, s.auxBuf + 0xC00); // cover point
            put<float>(buf, 0x978, 1.0f);     // remove range mult
        };
        seedPed(s.pedBuf, 1.0f);
        // Group fixture: leader membership[7], follower on
        // odd iters, embedded intelligence with seeded pairs.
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
        std::memset(s.groupBuf, 0, sizeof s.groupBuf);
        put<void*>(s.groupBuf, 0, s.pedBuf); // last responded to
        s.groupBuf[8] = static_cast<unsigned char>(iter & 1);
        put<void*>(s.groupBuf, 0x10, s.groupBuf); // membership group
        if (iter & 1) put<void*>(s.groupBuf, 0x18, s.pedBuf);
        put<void*>(s.groupBuf, 0x18 + 7 * 8, s.pedBuf); // leader
        put<float>(s.groupBuf, 0x58, 60.0f);
        put<void*>(s.groupBuf, 0x60, s.groupBuf); // intelligence group
        seedPairs(s.groupBuf, 0x60 + 0x18);
        seedPairs(s.groupBuf, 0x60 + 0x118);
        seedPairs(s.groupBuf, 0x60 + 0x218);
        seedPairs(s.groupBuf, 0x60 + 0x318);
        // Self object per class kind (see header).
        std::memset(s.objBuf, 0, sizeof s.objBuf);
        if (selfKind == 0) {
            seedPed(s.objBuf, 3.0f);
        } else if (selfKind == 1) { // CPedIntelligence
            put<void*>(s.objBuf, 0, s.pedBuf);
            put<void*>(s.objBuf, 0x20, s.subBuf);
            put<void*>(s.objBuf, 0x60, s.pedBuf);
            put<int>(s.objBuf, 0x160, iter);
            put<float>(s.objBuf, 0x168, 15.0f);
            put<float>(s.objBuf, 0x16C, 30.0f);
            put<int>(s.objBuf, 0x170, 3);
            put<float>(s.objBuf, 0x174, 30.0f);
            put<float>(s.objBuf, 0x178, 30.0f);
            put<void*>(s.objBuf, 0x428, s.entBuf);
        } else if (selfKind == 2) { // CPedGroupIntelligence
            put<void*>(s.objBuf, 0, s.groupBuf);
            seedPairs(s.objBuf, 0x18);
            seedPairs(s.objBuf, 0x118);
            seedPairs(s.objBuf, 0x218);
            seedPairs(s.objBuf, 0x318);
            put<int>(s.objBuf, 0x430, iter);
        }
        // Recording subtask: small-int pattern, entity lanes.
        {
            if (iter == 1 || iter == 2) {
                const unsigned char v = iter == 1 ? 1 : 2;
                for (size_t i = 0; i < 0xA8; ++i)
                    s.subBuf[i] = (i % 4 == 0) ? v : 0;
            } else {
                std::memset(s.subBuf, 0, 0xA8);
            }
            for (size_t off = 0; off < 0xA8; off += 8)
                put<void*>(s.subBuf, off, s.entBuf);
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
            put<int>(s.eventBuf, 0x08, 1 + iter); // accumulated time
            put<void*>(s.eventBuf, 0x18, s.eventBuf); // group inner event
            put<void*>(s.eventBuf, 0x20, s.pedBuf);
            put<void*>(s.eventBuf, 0x28, s.entBuf);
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
    void resetSide(bool origSide, int iter, int selfKind) {
        Side& s = origSide ? o : r;
        seedSide(s, iter, selfKind);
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
        seedGlobals(origSide, iter, s);
        std::srand(4242 + iter);
    }
    ~Guards() {
        restoreGlobals();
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
    long gr = rel(v, s.groupBuf, sizeof s.groupBuf);
    if (gr >= 0) return 0x9000 + gr;
    return 0x7FFF; // heap/other, both sides must agree on class
}

// Compare buffers with pointer-lane normalisation (wave 8).
void expectNorm(dt::Ctx& c, const unsigned char* obuf,
                const unsigned char* rbuf, size_t n, Guards& g,
                const void* fnO, const void* fnR, int patSeed,
                const char* what) {
    static unsigned char ob[0x8000], rb[0x8000];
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
        tryBuf(g.o.groupBuf, g.r.groupBuf, sizeof g.o.groupBuf, 0xC0000);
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
                     const void* fnR, int iter, const char* what,
                     int win) {
    expectNorm(c, g.o.objBuf, g.r.objBuf, win, g, fnO, fnR, -1, what);
    expectNorm(c, g.o.groupBuf, g.r.groupBuf, sizeof g.o.groupBuf,
               g, fnO, fnR, -1, what);
    expectNorm(c, g.o.globSnap, g.r.globSnap, g.globBytes, g, fnO,
               fnR, -1, what);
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

// flags: 1 = static (no self), 2 = ctor, 16 = void
// return (ctor/void: return register not compared),
// bits 2-3 = return kind (0 int/ptr, 1 float,
// 2 CVector). selfKind: 0 ped-like, 1 intelligence,
// 2 group intelligence, 3 none (static); win = self
// compare window (class size). kinds: one char per
// explicit argument -- p ped, e entity/vehicle/object,
// t task/allocator (recording subtask), n event,
// i intelligence, g ped group, A anim association (aux),
// a aux object, l empty list (aux), x vector ref (aux
// slot), y int/bool ref (aux slot), z float ref (aux
// slot), c col point (aux), d node address (aux),
// r route (aux), s string, P ped** lane, E entity**
// lane, m matrix, q task pair (aux), k clump,
// o pool slot 0 (operator delete), I small int, B bool,
// F float, V CVector by value, W CVector2D by value.
struct Entry { const char* sym; const char* vtable;
               const char* kinds; int flags; int selfKind;
               int win; };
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
            g.resetSide(origSide, iter, e.selfKind);
            void* vt = origSide ? ovt : rvt;
            if (e.selfKind == 0) // ped-like: real class vtable
                put<void*>(s.objBuf, 0,
                           vt ? static_cast<unsigned char*>(vt) + 0x10
                              : static_cast<void*>(g_genericVtable));
            put<void*>(s.subBuf, 0x08, s.subBuf); // parent chain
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
                case 'g': xa[xi++] = s.groupBuf; break;
                case 'A': xa[xi++] = s.auxBuf; break;
                case 'a': xa[xi++] = s.auxBuf + 0xC00; break;
                case 'q': xa[xi++] = s.auxBuf + 0xD00; break;
                case 'k': xa[xi++] = s.clumpBuf; break;
                case 'o': xa[xi++] = s.entBuf; break;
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
            g.snapshotGlobals(origSide);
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
        expectSideState(c, g, fnO, fnR, iter, e.sym, e.win);
    }
}

const Entry kEntries[] = {
    {"_ZN4CPed24CreateDeadPedPickupCoorsEPfS0_S0_", "_ZTV4CPed", "zzz", 16, 0, 0x988}, // CPed::CreateDeadPedPickupCoors(float*, float*, float*)
    {"_ZN4CPedC1Ej", "_ZTV4CPed", "I", 18, 0, 0x988}, // CPed::CPed(unsigned int)
    {"_ZN4CPedC2Ej", "_ZTV4CPed", "I", 18, 0, 0x988}, // CPed::CPed(unsigned int)
    {"_ZN4CPed10GiveWeaponE11eWeaponTypejb", "_ZTV4CPed", "IIB", 0, 0, 0x988}, // CPed::GiveWeapon(eWeaponType, unsigned int, bool)
    {"_ZN4CPedD1Ev", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::~CPed()
    {"_ZN4CPedD2Ev", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::~CPed()
    {"_ZN4CPed17ReleaseCoverPointEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ReleaseCoverPoint()
    {"_ZN4CPed12ClearWeaponsEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ClearWeapons()
    {"_ZN4CPeddlEPv", "", "o", 1, 3, 0xA8}, // CPed::operator delete(void*)
    {"_ZN4CPednwEm", "", "I", 1, 3, 0xA8}, // CPed::operator new(unsigned long)
    {"_ZN4CPednwEmi", "", "II", 1, 3, 0xA8}, // CPed::operator new(unsigned long, int)
    {"_ZN4CPeddlEPvi", "", "oI", 1, 3, 0xA8}, // CPed::operator delete(void*, int)
    {"_ZN4CPed10InitialiseEv", "", "", 17, 3, 0xA8}, // CPed::Initialise()
    {"_ZN4CPed16SetCharCreatedByEh", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::SetCharCreatedBy(unsigned char)
    {"_ZN4CPed26SetPedDefaultDecisionMakerEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::SetPedDefaultDecisionMaker()
    {"_ZN4CPed13SetModelIndexEj", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::SetModelIndex(unsigned int)
    {"_ZN4CPed11SetPedStatsE9ePedStats", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::SetPedStats(ePedStats)
    {"_ZN4CPed14DeleteRwObjectEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::DeleteRwObject()
    {"_ZN4CPed12CanSeeEntityEP7CEntityf", "_ZTV4CPed", "eF", 0, 0, 0x988}, // CPed::CanSeeEntity(CEntity*, float)
    {"_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb", "_ZTV4CPed", "IeB", 0, 0, 0x988}, // CPed::PositionPedOutOfCollision(int, CVehicle*, bool)
    {"_ZN4CPed28PositionAnyPedOutOfCollisionEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::PositionAnyPedOutOfCollision()
    {"_ZN4CPed22OurPedCanSeeThisEntityEP7CEntityb", "_ZTV4CPed", "eB", 0, 0, 0x988}, // CPed::OurPedCanSeeThisEntity(CEntity*, bool)
    {"_ZN4CPed8SortPedsEPPS_ii", "_ZTV4CPed", "PII", 16, 0, 0x988}, // CPed::SortPeds(CPed**, int, int)
    {"_ZN4CPed11SetMoveAnimEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::SetMoveAnim()
    {"_ZN4CPed16SetMoveAnimSpeedEP21CAnimBlendAssociation", "_ZTV4CPed", "A", 16, 0, 0x988}, // CPed::SetMoveAnimSpeed(CAnimBlendAssociation*)
    {"_ZN4CPed13ClearLookFlagEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ClearLookFlag()
    {"_ZN4CPed19StopNonPartialAnimsEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::StopNonPartialAnims()
    {"_ZN4CPed22RestartNonPartialAnimsEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::RestartNonPartialAnims()
    {"_ZN4CPed11SetLookFlagEfbb", "_ZTV4CPed", "FBB", 16, 0, 0x988}, // CPed::SetLookFlag(float, bool, bool)
    {"_ZN4CPed11SetLookFlagEP7CEntitybb", "_ZTV4CPed", "eBB", 16, 0, 0x988}, // CPed::SetLookFlag(CEntity*, bool, bool)
    {"_ZN4CPed9ClearLookEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ClearLook()
    {"_ZN4CPed10SetAimFlagEf", "_ZTV4CPed", "F", 16, 0, 0x988}, // CPed::SetAimFlag(float)
    {"_ZN4CPed14GetWeaponSkillEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::GetWeaponSkill()
    {"_ZN4CPed10SetAimFlagEP7CEntity", "_ZTV4CPed", "e", 16, 0, 0x988}, // CPed::SetAimFlag(CEntity*)
    {"_ZN4CPed25CanWeRunAndFireWithWeaponEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::CanWeRunAndFireWithWeapon()
    {"_ZN4CPed20CalculateNewVelocityEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::CalculateNewVelocity()
    {"_ZN4CPed34WorkOutHeadingForMovingFirstPersonEf", "_ZTV4CPed", "F", 4, 0, 0x988}, // CPed::WorkOutHeadingForMovingFirstPerson(float)
    {"_ZN4CPed14UpdatePositionEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::UpdatePosition()
    {"_ZN4CPed23CalculateNewOrientationEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::CalculateNewOrientation()
    {"_ZN4CPed11SetPedStateE9ePedState", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::SetPedState(ePedState)
    {"_ZN4CPed15ProcessBuoyancyEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ProcessBuoyancy()
    {"_ZN4CPed26GetTransformedBonePositionER5RwV3djb", "_ZTV4CPed", "xIB", 16, 0, 0x988}, // CPed::GetTransformedBonePosition(RwV3d&, unsigned int, bool)
    {"_ZN4CPed20RequestDelayedWeaponEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::RequestDelayedWeapon()
    {"_ZN4CPed13PlayFootStepsEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::PlayFootSteps()
    {"_ZN4CPed22ProcessEntityCollisionEP7CEntityP9CColPoint", "_ZTV4CPed", "ec", 0, 0, 0x988}, // CPed::ProcessEntityCollision(CEntity*, CColPoint*)
    {"_ZN4CPed17GetLocalDirectionERK9CVector2D", "_ZTV4CPed", "x", 0, 0, 0x988}, // CPed::GetLocalDirection(CVector2D const&)
    {"_ZN4CPed12DoFootLandedEbh", "_ZTV4CPed", "BI", 16, 0, 0x988}, // CPed::DoFootLanded(bool, unsigned char)
    {"_ZN4CPed15GetBonePositionER5RwV3djb", "_ZTV4CPed", "xIB", 16, 0, 0x988}, // CPed::GetBonePosition(RwV3d&, unsigned int, bool)
    {"_ZN4CPed12CanBeDeletedEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::CanBeDeleted()
    {"_ZN4CPed14AddWeaponModelEi", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::AddWeaponModel(int)
    {"_ZN4CPed17RemoveWeaponModelEi", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::RemoveWeaponModel(int)
    {"_ZN4CPed15AddGogglesModelEiPb", "_ZTV4CPed", "Iy", 16, 0, 0x988}, // CPed::AddGogglesModel(int, bool*)
    {"_ZN4CPed18RemoveGogglesModelEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::RemoveGogglesModel()
    {"_ZN4CPed12PutOnGogglesEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::PutOnGoggles()
    {"_ZN4CPed14TakeOffGogglesEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::TakeOffGoggles()
    {"_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej", "_ZTV4CPed", "II", 16, 0, 0x988}, // CPed::GiveDelayedWeapon(eWeaponType, unsigned int)
    {"_ZN4CPed30DropEntityThatThisPedIsHoldingEh", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::DropEntityThatThisPedIsHolding(unsigned char)
    {"_ZN4CPed13GetWeaponSlotE11eWeaponType", "_ZTV4CPed", "I", 0, 0, 0x988}, // CPed::GetWeaponSlot(eWeaponType)
    {"_ZN4CPed16SetCurrentWeaponEi", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::SetCurrentWeapon(int)
    {"_ZN4CPed16SetCurrentWeaponE11eWeaponType", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::SetCurrentWeapon(eWeaponType)
    {"_ZN4CPed9GrantAmmoE11eWeaponTypej", "_ZTV4CPed", "II", 16, 0, 0x988}, // CPed::GrantAmmo(eWeaponType, unsigned int)
    {"_ZN4CPed7SetAmmoE11eWeaponTypej", "_ZTV4CPed", "II", 16, 0, 0x988}, // CPed::SetAmmo(eWeaponType, unsigned int)
    {"_ZN4CPed11ClearWeaponE11eWeaponType", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::ClearWeapon(eWeaponType)
    {"_ZN4CPed23DoWeHaveWeaponAvailableE11eWeaponType", "_ZTV4CPed", "I", 0, 0, 0x988}, // CPed::DoWeHaveWeaponAvailable(eWeaponType)
    {"_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::RemoveWeaponWhenEnteringVehicle(int)
    {"_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ReplaceWeaponWhenExitingVehicle()
    {"_ZN4CPed31RemoveWeaponForScriptedCutsceneEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::RemoveWeaponForScriptedCutscene()
    {"_ZN4CPed32ReplaceWeaponForScriptedCutsceneEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ReplaceWeaponForScriptedCutscene()
    {"_ZN4CPed10DoGunFlashEib", "_ZTV4CPed", "IB", 0, 0, 0x988}, // CPed::DoGunFlash(int, bool)
    {"_ZN4CPed16SetGunFlashAlphaEb", "_ZTV4CPed", "B", 16, 0, 0x988}, // CPed::SetGunFlashAlpha(bool)
    {"_ZN4CPed18ResetGunFlashAlphaEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ResetGunFlashAlpha()
    {"_ZN4CPed14GetWeaponSkillE11eWeaponType", "_ZTV4CPed", "I", 0, 0, 0x988}, // CPed::GetWeaponSkill(eWeaponType)
    {"_ZN4CPed18GetBikeRidingSkillEv", "_ZTV4CPed", "", 4, 0, 0x988}, // CPed::GetBikeRidingSkill()
    {"_ZN4CPed30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_", "_ZTV4CPed", "eByyyy", 16, 0, 0x988}, // CPed::SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&, bool&, bool&, bool&)
    {"_ZN4CPed31SpecialEntityCalcCollisionStepsERbS0_", "_ZTV4CPed", "yy", 0, 0, 0x988}, // CPed::SpecialEntityCalcCollisionSteps(bool&, bool&)
    {"_ZN4CPed7SetLookEf", "_ZTV4CPed", "F", 16, 0, 0x988}, // CPed::SetLook(float)
    {"_ZN4CPed7SetLookEP7CEntity", "_ZTV4CPed", "e", 16, 0, 0x988}, // CPed::SetLook(CEntity*)
    {"_ZN4CPed12SetLookTimerEj", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::SetLookTimer(unsigned int)
    {"_ZN4CPed4LookEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::Look()
    {"_ZN4CPed8TurnBodyEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::TurnBody()
    {"_ZN4CPed8TeleportE7CVectorh", "_ZTV4CPed", "VI", 16, 0, 0x988}, // CPed::Teleport(CVector, unsigned char)
    {"_ZN4CPed14IsPointerValidEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::IsPointerValid()
    {"_ZN4CPed19SetPedPositionInCarEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::SetPedPositionInCar()
    {"_ZN4CPed18RestoreHeadingRateEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::RestoreHeadingRate()
    {"_ZN4CPed20RestoreHeadingRateCBEP21CAnimBlendAssociationPv", "", "Ap", 17, 3, 0xA8}, // CPed::RestoreHeadingRateCB(CAnimBlendAssociation*, void*)
    {"_ZN4CPed30FlagToDestroyWhenNextProcessedEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::FlagToDestroyWhenNextProcessed()
    {"_ZN4CPed15SetRadioStationEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::SetRadioStation()
    {"_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf11eWeaponType", "_ZTV4CPed", "eVIFI", 0, 0, 0x988}, // CPed::AttachPedToEntity(CEntity*, CVector, unsigned short, float, eWeaponType)
    {"_ZN4CPed19PositionAttachedPedEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::PositionAttachedPed()
    {"_ZN4CPed15AttachPedToBikeEP7CEntity7CVectortff11eWeaponType", "_ZTV4CPed", "eVIFFI", 0, 0, 0x988}, // CPed::AttachPedToBike(CEntity*, CVector, unsigned short, float, float, eWeaponType)
    {"_ZN4CPed20DettachPedFromEntityEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::DettachPedFromEntity()
    {"_ZN4CPed7UndressEPc", "_ZTV4CPed", "s", 16, 0, 0x988}, // CPed::Undress(char*)
    {"_ZN4CPed5DressEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::Dress()
    {"_ZN4CPed14GetHoldingTaskEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::GetHoldingTask()
    {"_ZN4CPed29GetEntityThatThisPedIsHoldingEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::GetEntityThatThisPedIsHolding()
    {"_ZN4CPed34CanThrowEntityThatThisPedIsHoldingEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::CanThrowEntityThatThisPedIsHolding()
    {"_ZN4CPed21GiveObjectToPedToHoldEih", "_ZTV4CPed", "II", 0, 0, 0x988}, // CPed::GiveObjectToPedToHold(int, unsigned char)
    {"_ZN4CPed24GiveWeaponAtStartOfFightEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::GiveWeaponAtStartOfFight()
    {"_ZN4CPed25GiveWeaponWhenJoiningGangEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::GiveWeaponWhenJoiningGang()
    {"_ZN4CPed19IsPlayingHandSignalEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::IsPlayingHandSignal()
    {"_ZN4CPed21StopPlayingHandSignalEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::StopPlayingHandSignal()
    {"_ZN4CPed16GetWalkAnimSpeedEv", "_ZTV4CPed", "", 4, 0, 0x988}, // CPed::GetWalkAnimSpeed()
    {"_ZN4CPed21SetWeaponLockOnTargetEP7CEntity", "_ZTV4CPed", "e", 16, 0, 0x988}, // CPed::SetWeaponLockOnTarget(CEntity*)
    {"_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b", "_ZTV4CPed", "xxB", 16, 0, 0x988}, // CPed::GetHeadAndFootPositions(CVector&, CVector&, bool)
    {"_ZN4CPed13GetPedTalkingEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::GetPedTalking()
    {"_ZN4CPed16DisablePedSpeechEs", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::DisablePedSpeech(short)
    {"_ZN4CPed15EnablePedSpeechEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::EnablePedSpeech()
    {"_ZN4CPed31DisablePedSpeechForScriptSpeechEs", "_ZTV4CPed", "I", 16, 0, 0x988}, // CPed::DisablePedSpeechForScriptSpeech(short)
    {"_ZN4CPed30EnablePedSpeechForScriptSpeechEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::EnablePedSpeechForScriptSpeech()
    {"_ZN4CPed22CanPedHoldConversationEv", "_ZTV4CPed", "", 0, 0, 0x988}, // CPed::CanPedHoldConversation()
    {"_ZN4CPed9SayScriptEihhh", "_ZTV4CPed", "IIII", 16, 0, 0x988}, // CPed::SayScript(int, unsigned char, unsigned char, unsigned char)
    {"_ZN4CPed3SayEtjfhhh", "_ZTV4CPed", "IIFIII", 0, 0, 0x988}, // CPed::Say(unsigned short, unsigned int, float, unsigned char, unsigned char, unsigned char)
    {"_ZN4CPed14RemoveBodyPartEia", "_ZTV4CPed", "II", 16, 0, 0x988}, // CPed::RemoveBodyPart(int, signed char)
    {"_ZN4CPed19DoesLOSBulletHitPedER9CColPoint", "_ZTV4CPed", "c", 0, 0, 0x988}, // CPed::DoesLOSBulletHitPed(CColPoint&)
    {"_ZN4CPed17IsPedHeadAbovePosEf", "_ZTV4CPed", "F", 0, 0, 0x988}, // CPed::IsPedHeadAbovePos(float)
    {"_ZN4CPed17RemoveWeaponAnimsEif", "_ZTV4CPed", "IF", 16, 0, 0x988}, // CPed::RemoveWeaponAnims(int, float)
    {"_ZN21CPedGroupIntelligenceC1Ev", "", "", 18, 2, 0x438}, // CPedGroupIntelligence::CPedGroupIntelligence()
    {"_ZN21CPedGroupIntelligenceC2Ev", "", "", 18, 2, 0x438}, // CPedGroupIntelligence::CPedGroupIntelligence()
    {"_ZN21CPedGroupIntelligence5FlushEv", "", "", 16, 2, 0x438}, // CPedGroupIntelligence::Flush()
    {"_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi", "", "I", 16, 2, 0x438}, // CPedGroupIntelligence::SetDefaultTaskAllocatorType(int)
    {"_ZN21CPedGroupIntelligence23SetDefaultTaskAllocatorEPK29CPedGroupDefaultTaskAllocator", "", "a", 16, 2, 0x438}, // CPedGroupIntelligence::SetDefaultTaskAllocator(CPedGroupDefaultTaskAllocator const*)
    {"_ZN21CPedGroupIntelligence19ComputeDefaultTasksEP4CPed", "", "p", 16, 2, 0x438}, // CPedGroupIntelligence::ComputeDefaultTasks(CPed*)
    {"_ZN21CPedGroupIntelligence23SetPrimaryTaskAllocatorEP14CTaskAllocator", "", "t", 16, 2, 0x438}, // CPedGroupIntelligence::SetPrimaryTaskAllocator(CTaskAllocator*)
    {"_ZN21CPedGroupIntelligence29SetEventResponseTaskAllocatorEP14CTaskAllocator", "", "t", 16, 2, 0x438}, // CPedGroupIntelligence::SetEventResponseTaskAllocator(CTaskAllocator*)
    {"_ZN21CPedGroupIntelligence8AddEventER6CEvent", "", "n", 0, 2, 0x438}, // CPedGroupIntelligence::AddEvent(CEvent&)
    {"_ZN21CPedGroupIntelligence20SetEventResponseTaskEP4CPedbRK5CTaskbS4_i", "", "pBtBtI", 16, 2, 0x438}, // CPedGroupIntelligence::SetEventResponseTask(CPed*, bool, CTask const&, bool, CTask const&, int)
    {"_ZN21CPedGroupIntelligence7SetTaskEP4CPedRK5CTaskP12CPedTaskPairib", "", "ptqIB", 16, 2, 0x438}, // CPedGroupIntelligence::SetTask(CPed*, CTask const&, CPedTaskPair*, int, bool)
    {"_ZN21CPedGroupIntelligence20SetScriptCommandTaskEP4CPedRK5CTask", "", "pt", 16, 2, 0x438}, // CPedGroupIntelligence::SetScriptCommandTask(CPed*, CTask const&)
    {"_ZN21CPedGroupIntelligence14SetDefaultTaskEP4CPedRK5CTask", "", "pt", 16, 2, 0x438}, // CPedGroupIntelligence::SetDefaultTask(CPed*, CTask const&)
    {"_ZN21CPedGroupIntelligence7SetTaskEiRK5CTaskP12CPedTaskPairib", "", "ItqIB", 16, 2, 0x438}, // CPedGroupIntelligence::SetTask(int, CTask const&, CPedTaskPair*, int, bool)
    {"_ZNK21CPedGroupIntelligence11GetTaskMainEP4CPed", "", "p", 0, 2, 0x438}, // CPedGroupIntelligence::GetTaskMain(CPed*) const
    {"_ZNK21CPedGroupIntelligence7GetTaskEP4CPedPK12CPedTaskPair", "", "pq", 0, 2, 0x438}, // CPedGroupIntelligence::GetTask(CPed*, CPedTaskPair const*) const
    {"_ZNK21CPedGroupIntelligence16GetTaskSecondaryEP4CPed", "", "p", 0, 2, 0x438}, // CPedGroupIntelligence::GetTaskSecondary(CPed*) const
    {"_ZNK21CPedGroupIntelligence20GetTaskSecondarySlotEP4CPed", "", "p", 0, 2, 0x438}, // CPedGroupIntelligence::GetTaskSecondarySlot(CPed*) const
    {"_ZNK21CPedGroupIntelligence11GetTaskSlotEP4CPedPK12CPedTaskPair", "", "pq", 0, 2, 0x438}, // CPedGroupIntelligence::GetTaskSlot(CPed*, CPedTaskPair const*) const
    {"_ZNK21CPedGroupIntelligence20GetTaskScriptCommandEP4CPed", "", "p", 0, 2, 0x438}, // CPedGroupIntelligence::GetTaskScriptCommand(CPed*) const
    {"_ZNK21CPedGroupIntelligence14GetTaskDefaultEP4CPed", "", "p", 0, 2, 0x438}, // CPedGroupIntelligence::GetTaskDefault(CPed*) const
    {"_ZN21CPedGroupIntelligence18ReportFinishedTaskEPK4CPedRK5CTask", "", "pt", 0, 2, 0x438}, // CPedGroupIntelligence::ReportFinishedTask(CPed const*, CTask const&)
    {"_ZN21CPedGroupIntelligence18ReportFinishedTaskEPK4CPedRK5CTaskP12CPedTaskPair", "", "ptq", 0, 2, 0x438}, // CPedGroupIntelligence::ReportFinishedTask(CPed const*, CTask const&, CPedTaskPair*)
    {"_ZN21CPedGroupIntelligence22ReportAllTasksFinishedEv", "", "", 16, 2, 0x438}, // CPedGroupIntelligence::ReportAllTasksFinished()
    {"_ZN21CPedGroupIntelligence22ReportAllTasksFinishedEP12CPedTaskPair", "", "q", 16, 2, 0x438}, // CPedGroupIntelligence::ReportAllTasksFinished(CPedTaskPair*)
    {"_ZN21CPedGroupIntelligence31ReportAllBarScriptTasksFinishedEv", "", "", 16, 2, 0x438}, // CPedGroupIntelligence::ReportAllBarScriptTasksFinished()
    {"_ZNK21CPedGroupIntelligence19IsCurrentEventValidEv", "", "", 0, 2, 0x438}, // CPedGroupIntelligence::IsCurrentEventValid() const
    {"_ZN21CPedGroupIntelligence25ComputeScriptCommandTasksEv", "", "", 16, 2, 0x438}, // CPedGroupIntelligence::ComputeScriptCommandTasks()
    {"_ZN21CPedGroupIntelligence24ProcessIgnorePlayerGroupEv", "", "", 16, 2, 0x438}, // CPedGroupIntelligence::ProcessIgnorePlayerGroup()
    {"_ZN21CPedGroupIntelligence10FlushTasksEP12CPedTaskPairP4CPed", "", "qp", 16, 2, 0x438}, // CPedGroupIntelligence::FlushTasks(CPedTaskPair*, CPed*)
    {"_ZN21CPedGroupIntelligence7ProcessEv", "", "", 16, 2, 0x438}, // CPedGroupIntelligence::Process()
    {"_ZN21CPedGroupIntelligence25ComputeEventResponseTasksEv", "", "", 16, 2, 0x438}, // CPedGroupIntelligence::ComputeEventResponseTasks()
    {"_ZN18CGroupEventHandler25ComputeEventResponseTasksERK16CEventGroupEventP9CPedGroup", "", "ng", 1, 3, 0xA8}, // CGroupEventHandler::ComputeEventResponseTasks(CEventGroupEvent const&, CPedGroup*)
    {"_ZN18CGroupEventHandler31ComputeResponseLeaderEnteredCarERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseLeaderEnteredCar(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler30ComputeResponseLeaderExitedCarERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseLeaderExitedCar(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler35ComputeResponsLeaderQuitEnteringCarERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponsLeaderQuitEnteringCar(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler30ComputeResponseLeaderEnterExitERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseLeaderEnterExit(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler24ComputeResponsePedThreatERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponsePedThreat(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler24ComputeResponsePedFriendERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponsePedFriend(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler22ComputeResponseSeenCopERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseSeenCop(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler21ComputeResponseDamageERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseDamage(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler22ComputeResponseSexyPedERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseSexyPed(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler25ComputeResponseGunAimedAtERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseGunAimedAt(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler24ComputeResponseShotFiredERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseShotFired(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler28ComputeResponseDraggedOutCarERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseDraggedOutCar(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler28ComputeResponseVehicleDamageERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseVehicleDamage(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler28ComputeResponseNewGangMemberERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseNewGangMember(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler28ComputeResponsePlayerCommandERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponsePlayerCommand(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler21ComputeResponseDangerERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseDanger(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler28ComputeLeanOnVehicleResponseERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeLeanOnVehicleResponse(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler31ComputeKillThreatsBasicResponseEP9CPedGroupP4CPedS3_h", "", "gppI", 1, 3, 0xA8}, // CGroupEventHandler::ComputeKillThreatsBasicResponse(CPedGroup*, CPed*, CPed*, unsigned char)
    {"_ZN18CGroupEventHandler22ComputeFleePedResponseEP9CPedGroupP4CPedS3_h", "", "gppI", 1, 3, 0xA8}, // CGroupEventHandler::ComputeFleePedResponse(CPedGroup*, CPed*, CPed*, unsigned char)
    {"_ZN18CGroupEventHandler20ComputeStareResponseEP9CPedGroupP4CPedS3_ii", "", "gppII", 1, 3, 0xA8}, // CGroupEventHandler::ComputeStareResponse(CPedGroup*, CPed*, CPed*, int, int)
    {"_ZN18CGroupEventHandler27ComputeHassleThreatResponseEP9CPedGroupP4CPedS3_b", "", "gppB", 1, 3, 0xA8}, // CGroupEventHandler::ComputeHassleThreatResponse(CPedGroup*, CPed*, CPed*, bool)
    {"_ZN18CGroupEventHandler22ComputeMemberResponsesERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeMemberResponses(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler22ComputeDrivebyResponseEP9CPedGroupP4CPedS3_", "", "gpp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeDrivebyResponse(CPedGroup*, CPed*, CPed*)
    {"_ZN18CGroupEventHandler21ComputeDoDealResponseEP9CPedGroupP4CPedS3_", "", "gpp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeDoDealResponse(CPedGroup*, CPed*, CPed*)
    {"_ZN18CGroupEventHandler20ComputeGreetResponseEP9CPedGroupP4CPedS3_", "", "gpp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeGreetResponse(CPedGroup*, CPed*, CPed*)
    {"_ZN18CGroupEventHandler25ComputeHandSignalResponseEP9CPedGroupP4CPedS3_", "", "gpp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeHandSignalResponse(CPedGroup*, CPed*, CPed*)
    {"_ZN18CGroupEventHandler28ComputeHassleSexyPedResponseEP9CPedGroupP4CPedS3_", "", "gpp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeHassleSexyPedResponse(CPedGroup*, CPed*, CPed*)
    {"_ZN18CGroupEventHandler30ComputeKillPlayerBasicResponseEP9CPedGroupP4CPedS3_h", "", "gppI", 1, 3, 0xA8}, // CGroupEventHandler::ComputeKillPlayerBasicResponse(CPedGroup*, CPed*, CPed*, unsigned char)
    {"_ZN18CGroupEventHandler21ComputeResponseGatherERK6CEventP9CPedGroupP4CPed", "", "ngp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeResponseGather(CEvent const&, CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler21IsKillTaskAppropriateEP9CPedGroupP4CPed", "", "gp", 1, 3, 0xA8}, // CGroupEventHandler::IsKillTaskAppropriate(CPedGroup*, CPed*)
    {"_ZN18CGroupEventHandler28ComputeWalkAlongsideResponseEP9CPedGroupP4CPedS3_", "", "gpp", 1, 3, 0xA8}, // CGroupEventHandler::ComputeWalkAlongsideResponse(CPedGroup*, CPed*, CPed*)
    {"_ZNK16CPedIntelligence11GetTaskSwimEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetTaskSwim() const
    {"_ZNK16CPedIntelligence14GetTaskJetPackEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetTaskJetPack() const
    {"_ZNK16CPedIntelligence12GetTaskClimbEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetTaskClimb() const
    {"_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetMoveStateFromGoToTask() const
    {"_ZNK16CPedIntelligence22CanSeeEntityWithLightsEPK7CEntityb", "", "eB", 4, 1, 0x440}, // CPedIntelligence::CanSeeEntityWithLights(CEntity const*, bool) const
    {"_ZN16CPedIntelligence32FindRespectedFriendInInformRangeEv", "", "", 0, 1, 0x440}, // CPedIntelligence::FindRespectedFriendInInformRange()
    {"_ZNK16CPedIntelligence8RespectsERK4CPed", "", "p", 0, 1, 0x440}, // CPedIntelligence::Respects(CPed const&) const
    {"_ZNK16CPedIntelligence14FindTaskByTypeEi", "", "I", 0, 1, 0x440}, // CPedIntelligence::FindTaskByType(int) const
    {"_ZN16CPedIntelligenceC1EP4CPed", "", "p", 18, 1, 0x440}, // CPedIntelligence::CPedIntelligence(CPed*)
    {"_ZN16CPedIntelligenceC2EP4CPed", "", "p", 18, 1, 0x440}, // CPedIntelligence::CPedIntelligence(CPed*)
    {"_ZN16CPedIntelligenceD1Ev", "", "", 16, 1, 0x440}, // CPedIntelligence::~CPedIntelligence()
    {"_ZN16CPedIntelligenceD2Ev", "", "", 16, 1, 0x440}, // CPedIntelligence::~CPedIntelligence()
    {"_ZNK16CPedIntelligence16IsInHearingRangeERK7CVector", "", "x", 0, 1, 0x440}, // CPedIntelligence::IsInHearingRange(CVector const&) const
    {"_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector", "", "x", 0, 1, 0x440}, // CPedIntelligence::IsInSeeingRange(CVector const&) const
    {"_ZNK16CPedIntelligence15IsInSeeingRangeEP7CEntity", "", "e", 0, 1, 0x440}, // CPedIntelligence::IsInSeeingRange(CEntity*) const
    {"_ZNK16CPedIntelligence19IsRespondingToEventEi", "", "I", 0, 1, 0x440}, // CPedIntelligence::IsRespondingToEvent(int) const
    {"_ZN16CPedIntelligence19AddTaskPhysResponseEP5CTaskb", "", "tB", 16, 1, 0x440}, // CPedIntelligence::AddTaskPhysResponse(CTask*, bool)
    {"_ZN16CPedIntelligence24AddTaskEventResponseTempEP5CTaskb", "", "tB", 16, 1, 0x440}, // CPedIntelligence::AddTaskEventResponseTemp(CTask*, bool)
    {"_ZN16CPedIntelligence27AddTaskEventResponseNonTempEP5CTaskb", "", "tB", 16, 1, 0x440}, // CPedIntelligence::AddTaskEventResponseNonTemp(CTask*, bool)
    {"_ZN16CPedIntelligence26AddTaskPrimaryMaybeInGroupEP5CTaskb", "", "tB", 16, 1, 0x440}, // CPedIntelligence::AddTaskPrimaryMaybeInGroup(CTask*, bool)
    {"_ZNK16CPedIntelligence15GetTaskFightingEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetTaskFighting() const
    {"_ZNK16CPedIntelligence13GetTaskUseGunEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetTaskUseGun() const
    {"_ZNK16CPedIntelligence12GetTaskThrowEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetTaskThrow() const
    {"_ZNK16CPedIntelligence11GetTaskHoldEb", "", "B", 0, 1, 0x440}, // CPedIntelligence::GetTaskHold(bool) const
    {"_ZNK16CPedIntelligence11GetTaskDuckEb", "", "B", 0, 1, 0x440}, // CPedIntelligence::GetTaskDuck(bool) const
    {"_ZNK16CPedIntelligence12GetTaskInAirEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetTaskInAir() const
    {"_ZNK16CPedIntelligence17GetUsingParachuteEv", "", "", 0, 1, 0x440}, // CPedIntelligence::GetUsingParachute() const
    {"_ZN16CPedIntelligence20SetTaskDuckSecondaryEt", "", "I", 16, 1, 0x440}, // CPedIntelligence::SetTaskDuckSecondary(unsigned short)
    {"_ZN16CPedIntelligence22ClearTaskDuckSecondaryEv", "", "", 16, 1, 0x440}, // CPedIntelligence::ClearTaskDuckSecondary()
    {"_ZN16CPedIntelligence10ClearTasksEbb", "", "BB", 16, 1, 0x440}, // CPedIntelligence::ClearTasks(bool, bool)
    {"_ZN16CPedIntelligence16FlushImmediatelyEb", "", "B", 16, 1, 0x440}, // CPedIntelligence::FlushImmediately(bool)
    {"_ZN16CPedIntelligence12ProcessFirstEv", "", "", 16, 1, 0x440}, // CPedIntelligence::ProcessFirst()
    {"_ZN16CPedIntelligence20ProcessStaticCounterEv", "", "", 16, 1, 0x440}, // CPedIntelligence::ProcessStaticCounter()
    {"_ZN16CPedIntelligence7ProcessEv", "", "", 16, 1, 0x440}, // CPedIntelligence::Process()
    {"_ZN16CPedIntelligence25LookAtInterestingEntitiesEv", "", "", 16, 1, 0x440}, // CPedIntelligence::LookAtInterestingEntities()
    {"_ZN16CPedIntelligence19ProcessAfterProcColEv", "", "", 16, 1, 0x440}, // CPedIntelligence::ProcessAfterProcCol()
    {"_ZN16CPedIntelligence19ProcessEventHandlerEv", "", "", 16, 1, 0x440}, // CPedIntelligence::ProcessEventHandler()
    {"_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed", "", "p", 0, 1, 0x440}, // CPedIntelligence::IsFriendlyWith(CPed const&) const
    {"_ZNK16CPedIntelligence14IsThreatenedByERK4CPed", "", "p", 0, 1, 0x440}, // CPedIntelligence::IsThreatenedBy(CPed const&) const
    {"_ZN16CPedIntelligence21IsInACarOrEnteringOneEv", "", "", 0, 1, 0x440}, // CPedIntelligence::IsInACarOrEnteringOne()
    {"_ZN16CPedIntelligence10AreFriendsERK4CPedS2_", "", "pp", 1, 3, 0xA8}, // CPedIntelligence::AreFriends(CPed const&, CPed const&)
    {"_ZNK16CPedIntelligence25IsPedGoingSomewhereOnFootEv", "", "", 0, 1, 0x440}, // CPedIntelligence::IsPedGoingSomewhereOnFoot() const
    {"_ZN16CPedIntelligence17FlushIntelligenceEv", "", "", 16, 1, 0x440}, // CPedIntelligence::FlushIntelligence()
    {"_ZN16CPedIntelligence18TestForStealthKillEP4CPedb", "", "pB", 0, 1, 0x440}, // CPedIntelligence::TestForStealthKill(CPed*, bool)
    {"_ZN16CPedIntelligence20AddInterestingEntityEP7CEntity", "", "e", 16, 1, 0x440}, // CPedIntelligence::AddInterestingEntity(CEntity*)
    {"_ZN16CPedIntelligence23RemoveInterestingEntityEP7CEntity", "", "e", 0, 1, 0x440}, // CPedIntelligence::RemoveInterestingEntity(CEntity*)
    {"_ZN16CPedIntelligence28RemoveAllInterestingEntitiesEv", "", "", 16, 1, 0x440}, // CPedIntelligence::RemoveAllInterestingEntities()
    {"_ZN16CPedIntelligence20IsPedGoingForCarDoorEv", "", "", 0, 1, 0x440}, // CPedIntelligence::IsPedGoingForCarDoor()
    {"_ZN16CPedIntelligence39SortAndStaggerAllPedsEventScannerTimersEv", "", "", 16, 1, 0x440}, // CPedIntelligence::SortAndStaggerAllPedsEventScannerTimers()
    {"_ZN16CPedIntelligencenwEm", "", "I", 1, 3, 0xA8}, // CPedIntelligence::operator new(unsigned long)
    {"_ZN16CPedIntelligencenwEmi", "", "II", 1, 3, 0xA8}, // CPedIntelligence::operator new(unsigned long, int)
    {"_ZN16CPedIntelligencedlEPv", "", "o", 1, 3, 0xA8}, // CPedIntelligence::operator delete(void*)
    {"_ZN16CPedIntelligencedlEPvi", "", "oI", 1, 3, 0xA8}, // CPedIntelligence::operator delete(void*, int)
    {"_ZN10CPlayerPedC1Eib", "_ZTV10CPlayerPed", "IB", 18, 0, 0x998}, // CPlayerPed::CPlayerPed(int, bool)
    {"_ZN10CPlayerPedC2Eib", "_ZTV10CPlayerPed", "IB", 18, 0, 0x998}, // CPlayerPed::CPlayerPed(int, bool)
    {"_ZN10CPlayerPed15SetInitialStateEb", "_ZTV10CPlayerPed", "B", 16, 0, 0x998}, // CPlayerPed::SetInitialState(bool)
    {"_ZN10CPlayerPedD1Ev", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::~CPlayerPed()
    {"_ZN10CPlayerPedD2Ev", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::~CPlayerPed()
    {"_ZN10CPlayerPed14SetupPlayerPedEi", "", "I", 17, 3, 0xA8}, // CPlayerPed::SetupPlayerPed(int)
    {"_ZN10CPlayerPed15RemovePlayerPedEi", "", "I", 17, 3, 0xA8}, // CPlayerPed::RemovePlayerPed(int)
    {"_ZN10CPlayerPed19DeactivatePlayerPedEi", "", "I", 17, 3, 0xA8}, // CPlayerPed::DeactivatePlayerPed(int)
    {"_ZN10CPlayerPed19ReactivatePlayerPedEi", "", "I", 17, 3, 0xA8}, // CPlayerPed::ReactivatePlayerPed(int)
    {"_ZN10CPlayerPed15SetRealMoveAnimEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::SetRealMoveAnim()
    {"_ZN10CPlayerPed31TellGroupToStartFollowingPlayerEbbb", "_ZTV10CPlayerPed", "BBB", 16, 0, 0x998}, // CPlayerPed::TellGroupToStartFollowingPlayer(bool, bool, bool)
    {"_ZN10CPlayerPed16GetPadFromPlayerEv", "_ZTV10CPlayerPed", "", 0, 0, 0x998}, // CPlayerPed::GetPadFromPlayer()
    {"_ZN10CPlayerPed21CanPlayerStartMissionEv", "_ZTV10CPlayerPed", "", 0, 0, 0x998}, // CPlayerPed::CanPlayerStartMission()
    {"_ZN10CPlayerPed18HandlePlayerBreathEbf", "_ZTV10CPlayerPed", "BF", 16, 0, 0x998}, // CPlayerPed::HandlePlayerBreath(bool, float)
    {"_ZN10CPlayerPed25Clear3rdPersonMouseTargetEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::Clear3rdPersonMouseTarget()
    {"_ZN10CPlayerPed18HandleSprintEnergyEbf", "_ZTV10CPlayerPed", "BF", 0, 0, 0x998}, // CPlayerPed::HandleSprintEnergy(bool, float)
    {"_ZN10CPlayerPed17ClearWeaponTargetEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::ClearWeaponTarget()
    {"_ZN10CPlayerPed19ProcessWeaponSwitchEP4CPad", "_ZTV10CPlayerPed", "a", 16, 0, 0x998}, // CPlayerPed::ProcessWeaponSwitch(CPad*)
    {"_ZN10CPlayerPed17ProcessAnimGroupsEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::ProcessAnimGroups()
    {"_ZN10CPlayerPed21ProcessGroupBehaviourEP4CPad", "_ZTV10CPlayerPed", "a", 16, 0, 0x998}, // CPlayerPed::ProcessGroupBehaviour(CPad*)
    {"_ZNK10CPlayerPed8IsHiddenEv", "_ZTV10CPlayerPed", "", 0, 0, 0x998}, // CPlayerPed::IsHidden() const
    {"_ZN10CPlayerPed16ReApplyMoveAnimsEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::ReApplyMoveAnims()
    {"_ZN10CPlayerPed22GetButtonSprintResultsE11eSprintType", "_ZTV10CPlayerPed", "I", 4, 0, 0x998}, // CPlayerPed::GetButtonSprintResults(eSprintType)
    {"_ZN10CPlayerPed23DoesPlayerWantNewWeaponE11eWeaponTypeb", "_ZTV10CPlayerPed", "IB", 0, 0, 0x998}, // CPlayerPed::DoesPlayerWantNewWeapon(eWeaponType, bool)
    {"_ZN10CPlayerPed23MakeChangesForNewWeaponEi", "_ZTV10CPlayerPed", "I", 16, 0, 0x998}, // CPlayerPed::MakeChangesForNewWeapon(int)
    {"_ZN10CPlayerPed27PickWeaponAllowedFor2PlayerEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::PickWeaponAllowedFor2Player()
    {"_ZN10CPlayerPed23UpdateCameraWeaponModesEP4CPad", "_ZTV10CPlayerPed", "a", 16, 0, 0x998}, // CPlayerPed::UpdateCameraWeaponModes(CPad*)
    {"_ZN10CPlayerPed23MakeChangesForNewWeaponE11eWeaponType", "_ZTV10CPlayerPed", "I", 16, 0, 0x998}, // CPlayerPed::MakeChangesForNewWeapon(eWeaponType)
    {"_ZN10CPlayerPed23GetWeaponRadiusOnScreenEv", "_ZTV10CPlayerPed", "", 4, 0, 0x998}, // CPlayerPed::GetWeaponRadiusOnScreen()
    {"_ZN10CPlayerPed21FindSprayableBuildingEv", "_ZTV10CPlayerPed", "", 0, 0, 0x998}, // CPlayerPed::FindSprayableBuilding()
    {"_ZN10CPlayerPed22FindWeaponLockOnTargetEv", "_ZTV10CPlayerPed", "", 0, 0, 0x998}, // CPlayerPed::FindWeaponLockOnTarget()
    {"_ZN10CPlayerPed20CanIKReachThisTargetE7CVectorP7CWeaponb", "_ZTV10CPlayerPed", "VaB", 0, 0, 0x998}, // CPlayerPed::CanIKReachThisTarget(CVector, CWeapon*, bool)
    {"_ZN10CPlayerPed14EvaluateTargetEP7CEntityPS1_Pfffb", "_ZTV10CPlayerPed", "eEzFFB", 16, 0, 0x998}, // CPlayerPed::EvaluateTarget(CEntity*, CEntity**, float*, float, float, bool)
    {"_ZN10CPlayerPed18FindTargetPriorityEP7CEntity", "_ZTV10CPlayerPed", "e", 4, 0, 0x998}, // CPlayerPed::FindTargetPriority(CEntity*)
    {"_ZN10CPlayerPed26FindNextWeaponLockOnTargetEP7CEntityb", "_ZTV10CPlayerPed", "eB", 0, 0, 0x998}, // CPlayerPed::FindNextWeaponLockOnTarget(CEntity*, bool)
    {"_ZN10CPlayerPed26EvaluateNeighbouringTargetEP7CEntityPS1_Pfffb", "_ZTV10CPlayerPed", "eEzFFB", 16, 0, 0x998}, // CPlayerPed::EvaluateNeighbouringTarget(CEntity*, CEntity**, float*, float, float, bool)
    {"_ZN10CPlayerPed17HandleTapToTargetEffb", "_ZTV10CPlayerPed", "FFB", 16, 0, 0x998}, // CPlayerPed::HandleTapToTarget(float, float, bool)
    {"_ZN10CPlayerPed20HandleMeleeTargetingEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::HandleMeleeTargeting()
    {"_ZN10CPlayerPed24DoesTargetHaveToBeBrokenEP7CEntityP7CWeapon", "_ZTV10CPlayerPed", "ea", 0, 0, 0x998}, // CPlayerPed::DoesTargetHaveToBeBroken(CEntity*, CWeapon*)
    {"_ZN10CPlayerPed27Compute3rdPersonMouseTargetEb", "_ZTV10CPlayerPed", "B", 16, 0, 0x998}, // CPlayerPed::Compute3rdPersonMouseTarget(bool)
    {"_ZN10CPlayerPed6BustedEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::Busted()
    {"_ZN10CPlayerPed14SetWantedLevelEi", "_ZTV10CPlayerPed", "I", 16, 0, 0x998}, // CPlayerPed::SetWantedLevel(int)
    {"_ZN10CPlayerPed20SetWantedLevelNoDropEi", "_ZTV10CPlayerPed", "I", 16, 0, 0x998}, // CPlayerPed::SetWantedLevelNoDrop(int)
    {"_ZN10CPlayerPed16CheatWantedLevelEi", "_ZTV10CPlayerPed", "I", 16, 0, 0x998}, // CPlayerPed::CheatWantedLevel(int)
    {"_ZN10CPlayerPed25KeepAreaAroundPlayerClearEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::KeepAreaAroundPlayerClear()
    {"_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv", "_ZTV10CPlayerPed", "", 0, 0, 0x998}, // CPlayerPed::GetPlayerInfoForThisPlayerPed()
    {"_ZN10CPlayerPed17DoStuffToGoOnFireEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::DoStuffToGoOnFire()
    {"_ZN10CPlayerPed15ClearAdrenalineEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::ClearAdrenaline()
    {"_ZN10CPlayerPed23SetPlayerMoveBlendRatioEP7CVector", "_ZTV10CPlayerPed", "x", 16, 0, 0x998}, // CPlayerPed::SetPlayerMoveBlendRatio(CVector*)
    {"_ZN10CPlayerPed15FindPedToAttackEv", "_ZTV10CPlayerPed", "", 0, 0, 0x998}, // CPlayerPed::FindPedToAttack()
    {"_ZN10CPlayerPed18DisbandPlayerGroupEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::DisbandPlayerGroup()
    {"_ZN10CPlayerPed23MakeThisPedJoinOurGroupEP4CPed", "_ZTV10CPlayerPed", "p", 16, 0, 0x998}, // CPlayerPed::MakeThisPedJoinOurGroup(CPed*)
    {"_ZN10CPlayerPed24ForceGroupToAlwaysFollowEb", "_ZTV10CPlayerPed", "B", 16, 0, 0x998}, // CPlayerPed::ForceGroupToAlwaysFollow(bool)
    {"_ZN10CPlayerPed23ForceGroupToNeverFollowEb", "_ZTV10CPlayerPed", "B", 16, 0, 0x998}, // CPlayerPed::ForceGroupToNeverFollow(bool)
    {"_ZN10CPlayerPed28PlayerHasJustAttackedSomeoneEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::PlayerHasJustAttackedSomeone()
    {"_ZN10CPlayerPed19PlayerWantsToAttackEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::PlayerWantsToAttack()
    {"_ZN10CPlayerPed36MakeGroupRespondToPlayerTakingDamageERK12CEventDamage", "_ZTV10CPlayerPed", "n", 16, 0, 0x998}, // CPlayerPed::MakeGroupRespondToPlayerTakingDamage(CEventDamage const&)
    {"_ZN10CPlayerPed24MakePlayerGroupDisappearEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::MakePlayerGroupDisappear()
    {"_ZN10CPlayerPed23MakePlayerGroupReappearEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::MakePlayerGroupReappear()
    {"_ZN10CPlayerPed17ResetSprintEnergyEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::ResetSprintEnergy()
    {"_ZN10CPlayerPed19ControlButtonSprintE11eSprintType", "_ZTV10CPlayerPed", "I", 4, 0, 0x998}, // CPlayerPed::ControlButtonSprint(eSprintType)
    {"_ZN10CPlayerPed17ResetPlayerBreathEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::ResetPlayerBreath()
    {"_ZN11CPopulation6UpdateEb", "", "B", 17, 3, 0xA8}, // CPopulation::Update(bool)
    {"_ZN11CPopulation27RemovePedsIfThePoolGetsFullEv", "", "", 17, 3, 0xA8}, // CPopulation::RemovePedsIfThePoolGetsFull()
    {"_ZN11CPopulation25PedCreationDistMultiplierEv", "", "", 5, 3, 0xA8}, // CPopulation::PedCreationDistMultiplier()
    {"_ZN11CPopulation12ManageObjectEP7CObjectRK7CVector", "", "ex", 17, 3, 0xA8}, // CPopulation::ManageObject(CObject*, CVector const&)
    {"_ZN11CPopulation20ConvertToDummyObjectEP7CObject", "", "e", 17, 3, 0xA8}, // CPopulation::ConvertToDummyObject(CObject*)
    {"_ZN11CPopulation19ConvertToRealObjectEP12CDummyObject", "", "e", 17, 3, 0xA8}, // CPopulation::ConvertToRealObject(CDummyObject*)
    {"_ZN11CPopulation9ManagePedEP4CPedRK7CVector", "", "px", 17, 3, 0xA8}, // CPopulation::ManagePed(CPed*, CVector const&)
    {"_ZN11CPopulation9RemovePedEP4CPed", "", "p", 17, 3, 0xA8}, // CPopulation::RemovePed(CPed*)
    {"_ZN11CPopulation35FindNumberOfPedsWeCanPlaceOnBenchesEv", "", "", 1, 3, 0xA8}, // CPopulation::FindNumberOfPedsWeCanPlaceOnBenches()
    {"_ZN11CPopulation32FindPedDensityMultiplierCullZoneEv", "", "", 5, 3, 0xA8}, // CPopulation::FindPedDensityMultiplierCullZone()
    {"_ZN11CPopulation19RemoveAllRandomPedsEv", "", "", 17, 3, 0xA8}, // CPopulation::RemoveAllRandomPeds()
    {"_ZN11CPopulation31ConvertAllObjectsToDummyObjectsEv", "", "", 17, 3, 0xA8}, // CPopulation::ConvertAllObjectsToDummyObjects()
    {"_ZN11CPopulation21TestSafeForRealObjectEP12CDummyObject", "", "e", 1, 3, 0xA8}, // CPopulation::TestSafeForRealObject(CDummyObject*)
    {"_ZN11CPopulation22TestRoomForDummyObjectEP7CObject", "", "e", 1, 3, 0xA8}, // CPopulation::TestRoomForDummyObject(CObject*)
    {"_ZN11CPopulation31ChooseCivilianCoupleOccupationsERiS0_", "", "yy", 17, 3, 0xA8}, // CPopulation::ChooseCivilianCoupleOccupations(int&, int&)
    {"_ZN11CPopulation16PlaceGangMembersE8ePedTypeiRK7CVector", "", "IIx", 17, 3, 0xA8}, // CPopulation::PlaceGangMembers(ePedType, int, CVector const&)
    {"_ZN11CPopulation11IsSkateableERK7CVector", "", "x", 1, 3, 0xA8}, // CPopulation::IsSkateable(CVector const&)
    {"_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb", "", "IIxB", 1, 3, 0xA8}, // CPopulation::AddPed(ePedType, unsigned int, CVector const&, bool)
    {"_ZN11CPopulation22AddDeadPedInFrontOfCarERK7CVectorP8CVehicle", "", "xe", 1, 3, 0xA8}, // CPopulation::AddDeadPedInFrontOfCar(CVector const&, CVehicle*)
    {"_ZN11CPopulation21ArePedStatsCompatibleEii", "", "II", 1, 3, 0xA8}, // CPopulation::ArePedStatsCompatible(int, int)
    {"_ZN11CPopulation32PedMICanBeCreatedAtThisAttractorEiPc", "", "Is", 1, 3, 0xA8}, // CPopulation::PedMICanBeCreatedAtThisAttractor(int, char*)
    {"_ZN11CPopulation24ChooseCivilianOccupationEbbiiibbbPc", "", "BBIIIBBBs", 1, 3, 0xA8}, // CPopulation::ChooseCivilianOccupation(bool, bool, int, int, int, bool, bool, bool, char*)
    {"_ZN11CPopulation34ChooseCivilianOccupationForVehicleEbP8CVehicle", "", "Be", 1, 3, 0xA8}, // CPopulation::ChooseCivilianOccupationForVehicle(bool, CVehicle*)
    {"_ZN11CPopulation20ChooseGangOccupationEi", "", "I", 1, 3, 0xA8}, // CPopulation::ChooseGangOccupation(int)
    {"_ZN11CPopulation35FindSpecificDriverModelForCar_ToUseEi", "", "I", 1, 3, 0xA8}, // CPopulation::FindSpecificDriverModelForCar_ToUse(int)
    {"_ZN11CPopulation14UpdatePedCountEP4CPedh", "", "pI", 17, 3, 0xA8}, // CPopulation::UpdatePedCount(CPed*, unsigned char)
    {"_ZN11CPopulation30PlaceMallPedsAsStationaryGroupERK7CVectori", "", "xI", 17, 3, 0xA8}, // CPopulation::PlaceMallPedsAsStationaryGroup(CVector const&, int)
    {"_ZN11CPopulation30LoadSpecificDriverModelsForCarEi", "", "I", 17, 3, 0xA8}, // CPopulation::LoadSpecificDriverModelsForCar(int)
    {"_ZN11CPopulation32RemoveSpecificDriverModelsForCarEi", "", "I", 17, 3, 0xA8}, // CPopulation::RemoveSpecificDriverModelsForCar(int)
    {"_ZN11CPopulation27IsCorrectTimeOfDayForEffectEPK9C2dEffect", "", "a", 1, 3, 0xA8}, // CPopulation::IsCorrectTimeOfDayForEffect(C2dEffect const*)
    {"_ZN11CPopulation11PickGangCarEi", "", "I", 1, 3, 0xA8}, // CPopulation::PickGangCar(int)
    {"_ZN11CPopulation20PickRiotRoadBlockCarEv", "", "", 1, 3, 0xA8}, // CPopulation::PickRiotRoadBlockCar()
    {"_ZN11CPopulation25FindCarMultiplierMotorwayEv", "", "", 5, 3, 0xA8}, // CPopulation::FindCarMultiplierMotorway()
    {"_ZN4CPed14ProcessControlEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::ProcessControl()
    {"_ZN4CPed20ShoulderBoneRotationEP7RpClump", "_ZTV4CPed", "k", 16, 0, 0x988}, // CPed::ShoulderBoneRotation(RpClump*)
    {"_ZN4CPed9PreRenderEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::PreRender()
    {"_ZN4CPed18PreRenderAfterTestEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::PreRenderAfterTest()
    {"_ZN4CPed6RenderEv", "_ZTV4CPed", "", 16, 0, 0x988}, // CPed::Render()
    {"_ZN4CPed14KillPedWithCarEP8CVehiclefb", "_ZTV4CPed", "eFB", 16, 0, 0x988}, // CPed::KillPedWithCar(CVehicle*, float, bool)
    {"_ZN16CPedIntelligence21ProcessAfterPreRenderEv", "", "", 16, 1, 0x440}, // CPedIntelligence::ProcessAfterPreRender()
    {"_ZN10CPlayerPed14ProcessControlEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::ProcessControl()
    {"_ZN10CPlayerPed22DisplayTargettingDebugEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::DisplayTargettingDebug()
    {"_ZNK10CPlayerPed30DrawTriangleForMouseRecruitPedEv", "_ZTV10CPlayerPed", "", 16, 0, 0x998}, // CPlayerPed::DrawTriangleForMouseRecruitPed() const
    {"_ZN11CPopulation10InitialiseEv", "", "", 17, 3, 0xA8}, // CPopulation::Initialise()
    {"_ZN11CPopulation16ManagePopulationEv", "", "", 17, 3, 0xA8}, // CPopulation::ManagePopulation()
    {"_ZN11CPopulation25GeneratePedsAtStartOfGameEv", "", "", 17, 3, 0xA8}, // CPopulation::GeneratePedsAtStartOfGame()
    {"_ZN11CPopulation15AddToPopulationEffff", "", "FFFF", 1, 3, 0xA8}, // CPopulation::AddToPopulation(float, float, float, float)
    {"_ZN11CPopulation24GeneratePedsAtAttractorsE7CVectorffffii", "", "VFFFFII", 1, 3, 0xA8}, // CPopulation::GeneratePedsAtAttractors(CVector, float, float, float, float, int, int)
    {"_ZN11CPopulation19ManageAllPopulationEv", "", "", 17, 3, 0xA8}, // CPopulation::ManageAllPopulation()
    {"_ZN11CPopulation11PlaceCoupleE8ePedTypeiS0_i7CVector", "", "IIIIV", 17, 3, 0xA8}, // CPopulation::PlaceCouple(ePedType, int, ePedType, int, CVector)
    {"_ZN11CPopulation20CreateWaitingCoppersE7CVectorf", "", "VF", 17, 3, 0xA8}, // CPopulation::CreateWaitingCoppers(CVector, float)
    {"_ZN11CPopulation11AddPedInCarEP8CVehiclebiibb", "", "eBIIBB", 1, 3, 0xA8}, // CPopulation::AddPedInCar(CVehicle*, bool, int, int, bool, bool)
    {"_ZN11CPopulation16PopulateInteriorEi7CVector", "", "IV", 17, 3, 0xA8}, // CPopulation::PopulateInterior(int, CVector)
    {"_ZN11CPopulation17AddPedAtAttractorEiP9C2dEffect7CVectorP7CEntityi", "", "IaVeI", 1, 3, 0xA8}, // CPopulation::AddPedAtAttractor(int, C2dEffect*, CVector, CEntity*, int)
};

} // namespace

DT_TEST(ped_wave12, ped_w12_0,
    "_ZN4CPed24CreateDeadPedPickupCoorsEPfS0_S0_",
    "_ZN4CPedC1Ej",
    "_ZN4CPedC2Ej",
    "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
    "_ZN4CPedD1Ev",
    "_ZN4CPedD2Ev",
    "_ZN4CPed17ReleaseCoverPointEv",
    "_ZN4CPed12ClearWeaponsEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 0; i < 8; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_1,
    "_ZN4CPeddlEPv",
    "_ZN4CPednwEm",
    "_ZN4CPednwEmi",
    "_ZN4CPeddlEPvi",
    "_ZN4CPed10InitialiseEv",
    "_ZN4CPed16SetCharCreatedByEh",
    "_ZN4CPed26SetPedDefaultDecisionMakerEv",
    "_ZN4CPed13SetModelIndexEj") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 8; i < 16; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_2,
    "_ZN4CPed11SetPedStatsE9ePedStats",
    "_ZN4CPed14DeleteRwObjectEv",
    "_ZN4CPed12CanSeeEntityEP7CEntityf",
    "_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb",
    "_ZN4CPed28PositionAnyPedOutOfCollisionEv",
    "_ZN4CPed22OurPedCanSeeThisEntityEP7CEntityb",
    "_ZN4CPed8SortPedsEPPS_ii",
    "_ZN4CPed11SetMoveAnimEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 16; i < 24; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_3,
    "_ZN4CPed16SetMoveAnimSpeedEP21CAnimBlendAssociation",
    "_ZN4CPed13ClearLookFlagEv",
    "_ZN4CPed19StopNonPartialAnimsEv",
    "_ZN4CPed22RestartNonPartialAnimsEv",
    "_ZN4CPed11SetLookFlagEfbb",
    "_ZN4CPed11SetLookFlagEP7CEntitybb",
    "_ZN4CPed9ClearLookEv",
    "_ZN4CPed10SetAimFlagEf") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 24; i < 32; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_4,
    "_ZN4CPed14GetWeaponSkillEv",
    "_ZN4CPed10SetAimFlagEP7CEntity",
    "_ZN4CPed25CanWeRunAndFireWithWeaponEv",
    "_ZN4CPed20CalculateNewVelocityEv",
    "_ZN4CPed34WorkOutHeadingForMovingFirstPersonEf",
    "_ZN4CPed14UpdatePositionEv",
    "_ZN4CPed23CalculateNewOrientationEv",
    "_ZN4CPed11SetPedStateE9ePedState") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 32; i < 40; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_5,
    "_ZN4CPed15ProcessBuoyancyEv",
    "_ZN4CPed26GetTransformedBonePositionER5RwV3djb",
    "_ZN4CPed20RequestDelayedWeaponEv",
    "_ZN4CPed13PlayFootStepsEv",
    "_ZN4CPed22ProcessEntityCollisionEP7CEntityP9CColPoint",
    "_ZN4CPed17GetLocalDirectionERK9CVector2D",
    "_ZN4CPed12DoFootLandedEbh",
    "_ZN4CPed15GetBonePositionER5RwV3djb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 40; i < 48; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_6,
    "_ZN4CPed12CanBeDeletedEv",
    "_ZN4CPed14AddWeaponModelEi",
    "_ZN4CPed17RemoveWeaponModelEi",
    "_ZN4CPed15AddGogglesModelEiPb",
    "_ZN4CPed18RemoveGogglesModelEv",
    "_ZN4CPed12PutOnGogglesEv",
    "_ZN4CPed14TakeOffGogglesEv",
    "_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 48; i < 56; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_7,
    "_ZN4CPed30DropEntityThatThisPedIsHoldingEh",
    "_ZN4CPed13GetWeaponSlotE11eWeaponType",
    "_ZN4CPed16SetCurrentWeaponEi",
    "_ZN4CPed16SetCurrentWeaponE11eWeaponType",
    "_ZN4CPed9GrantAmmoE11eWeaponTypej",
    "_ZN4CPed7SetAmmoE11eWeaponTypej",
    "_ZN4CPed11ClearWeaponE11eWeaponType",
    "_ZN4CPed23DoWeHaveWeaponAvailableE11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 56; i < 64; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_8,
    "_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi",
    "_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv",
    "_ZN4CPed31RemoveWeaponForScriptedCutsceneEv",
    "_ZN4CPed32ReplaceWeaponForScriptedCutsceneEv",
    "_ZN4CPed10DoGunFlashEib",
    "_ZN4CPed16SetGunFlashAlphaEb",
    "_ZN4CPed18ResetGunFlashAlphaEv",
    "_ZN4CPed14GetWeaponSkillE11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 64; i < 72; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_9,
    "_ZN4CPed18GetBikeRidingSkillEv",
    "_ZN4CPed30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_",
    "_ZN4CPed31SpecialEntityCalcCollisionStepsERbS0_",
    "_ZN4CPed7SetLookEf",
    "_ZN4CPed7SetLookEP7CEntity",
    "_ZN4CPed12SetLookTimerEj",
    "_ZN4CPed4LookEv",
    "_ZN4CPed8TurnBodyEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 72; i < 80; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_10,
    "_ZN4CPed8TeleportE7CVectorh",
    "_ZN4CPed14IsPointerValidEv",
    "_ZN4CPed19SetPedPositionInCarEv",
    "_ZN4CPed18RestoreHeadingRateEv",
    "_ZN4CPed20RestoreHeadingRateCBEP21CAnimBlendAssociationPv",
    "_ZN4CPed30FlagToDestroyWhenNextProcessedEv",
    "_ZN4CPed15SetRadioStationEv",
    "_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 80; i < 88; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_11,
    "_ZN4CPed19PositionAttachedPedEv",
    "_ZN4CPed15AttachPedToBikeEP7CEntity7CVectortff11eWeaponType",
    "_ZN4CPed20DettachPedFromEntityEv",
    "_ZN4CPed7UndressEPc",
    "_ZN4CPed5DressEv",
    "_ZN4CPed14GetHoldingTaskEv",
    "_ZN4CPed29GetEntityThatThisPedIsHoldingEv",
    "_ZN4CPed34CanThrowEntityThatThisPedIsHoldingEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 88; i < 96; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_12,
    "_ZN4CPed21GiveObjectToPedToHoldEih",
    "_ZN4CPed24GiveWeaponAtStartOfFightEv",
    "_ZN4CPed25GiveWeaponWhenJoiningGangEv",
    "_ZN4CPed19IsPlayingHandSignalEv",
    "_ZN4CPed21StopPlayingHandSignalEv",
    "_ZN4CPed16GetWalkAnimSpeedEv",
    "_ZN4CPed21SetWeaponLockOnTargetEP7CEntity",
    "_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 96; i < 104; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_13,
    "_ZN4CPed13GetPedTalkingEv",
    "_ZN4CPed16DisablePedSpeechEs",
    "_ZN4CPed15EnablePedSpeechEv",
    "_ZN4CPed31DisablePedSpeechForScriptSpeechEs",
    "_ZN4CPed30EnablePedSpeechForScriptSpeechEv",
    "_ZN4CPed22CanPedHoldConversationEv",
    "_ZN4CPed9SayScriptEihhh",
    "_ZN4CPed3SayEtjfhhh") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 104; i < 112; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_14,
    "_ZN4CPed14RemoveBodyPartEia",
    "_ZN4CPed19DoesLOSBulletHitPedER9CColPoint",
    "_ZN4CPed17IsPedHeadAbovePosEf",
    "_ZN4CPed17RemoveWeaponAnimsEif",
    "_ZN21CPedGroupIntelligenceC1Ev",
    "_ZN21CPedGroupIntelligenceC2Ev",
    "_ZN21CPedGroupIntelligence5FlushEv",
    "_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 112; i < 120; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_15,
    "_ZN21CPedGroupIntelligence23SetDefaultTaskAllocatorEPK29CPedGroupDefaultTaskAllocator",
    "_ZN21CPedGroupIntelligence19ComputeDefaultTasksEP4CPed",
    "_ZN21CPedGroupIntelligence23SetPrimaryTaskAllocatorEP14CTaskAllocator",
    "_ZN21CPedGroupIntelligence29SetEventResponseTaskAllocatorEP14CTaskAllocator",
    "_ZN21CPedGroupIntelligence8AddEventER6CEvent",
    "_ZN21CPedGroupIntelligence20SetEventResponseTaskEP4CPedbRK5CTaskbS4_i",
    "_ZN21CPedGroupIntelligence7SetTaskEP4CPedRK5CTaskP12CPedTaskPairib",
    "_ZN21CPedGroupIntelligence20SetScriptCommandTaskEP4CPedRK5CTask") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 120; i < 128; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_16,
    "_ZN21CPedGroupIntelligence14SetDefaultTaskEP4CPedRK5CTask",
    "_ZN21CPedGroupIntelligence7SetTaskEiRK5CTaskP12CPedTaskPairib",
    "_ZNK21CPedGroupIntelligence11GetTaskMainEP4CPed",
    "_ZNK21CPedGroupIntelligence7GetTaskEP4CPedPK12CPedTaskPair",
    "_ZNK21CPedGroupIntelligence16GetTaskSecondaryEP4CPed",
    "_ZNK21CPedGroupIntelligence20GetTaskSecondarySlotEP4CPed",
    "_ZNK21CPedGroupIntelligence11GetTaskSlotEP4CPedPK12CPedTaskPair",
    "_ZNK21CPedGroupIntelligence20GetTaskScriptCommandEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 128; i < 136; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_17,
    "_ZNK21CPedGroupIntelligence14GetTaskDefaultEP4CPed",
    "_ZN21CPedGroupIntelligence18ReportFinishedTaskEPK4CPedRK5CTask",
    "_ZN21CPedGroupIntelligence18ReportFinishedTaskEPK4CPedRK5CTaskP12CPedTaskPair",
    "_ZN21CPedGroupIntelligence22ReportAllTasksFinishedEv",
    "_ZN21CPedGroupIntelligence22ReportAllTasksFinishedEP12CPedTaskPair",
    "_ZN21CPedGroupIntelligence31ReportAllBarScriptTasksFinishedEv",
    "_ZNK21CPedGroupIntelligence19IsCurrentEventValidEv",
    "_ZN21CPedGroupIntelligence25ComputeScriptCommandTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 136; i < 144; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_18,
    "_ZN21CPedGroupIntelligence24ProcessIgnorePlayerGroupEv",
    "_ZN21CPedGroupIntelligence10FlushTasksEP12CPedTaskPairP4CPed",
    "_ZN21CPedGroupIntelligence7ProcessEv",
    "_ZN21CPedGroupIntelligence25ComputeEventResponseTasksEv",
    "_ZN18CGroupEventHandler25ComputeEventResponseTasksERK16CEventGroupEventP9CPedGroup",
    "_ZN18CGroupEventHandler31ComputeResponseLeaderEnteredCarERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler30ComputeResponseLeaderExitedCarERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler35ComputeResponsLeaderQuitEnteringCarERK6CEventP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 144; i < 152; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_19,
    "_ZN18CGroupEventHandler30ComputeResponseLeaderEnterExitERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler24ComputeResponsePedThreatERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler24ComputeResponsePedFriendERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler22ComputeResponseSeenCopERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler21ComputeResponseDamageERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler22ComputeResponseSexyPedERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler25ComputeResponseGunAimedAtERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler24ComputeResponseShotFiredERK6CEventP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 152; i < 160; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_20,
    "_ZN18CGroupEventHandler28ComputeResponseDraggedOutCarERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler28ComputeResponseVehicleDamageERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler28ComputeResponseNewGangMemberERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler28ComputeResponsePlayerCommandERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler21ComputeResponseDangerERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler28ComputeLeanOnVehicleResponseERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler31ComputeKillThreatsBasicResponseEP9CPedGroupP4CPedS3_h",
    "_ZN18CGroupEventHandler22ComputeFleePedResponseEP9CPedGroupP4CPedS3_h") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 160; i < 168; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_21,
    "_ZN18CGroupEventHandler20ComputeStareResponseEP9CPedGroupP4CPedS3_ii",
    "_ZN18CGroupEventHandler27ComputeHassleThreatResponseEP9CPedGroupP4CPedS3_b",
    "_ZN18CGroupEventHandler22ComputeMemberResponsesERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler22ComputeDrivebyResponseEP9CPedGroupP4CPedS3_",
    "_ZN18CGroupEventHandler21ComputeDoDealResponseEP9CPedGroupP4CPedS3_",
    "_ZN18CGroupEventHandler20ComputeGreetResponseEP9CPedGroupP4CPedS3_",
    "_ZN18CGroupEventHandler25ComputeHandSignalResponseEP9CPedGroupP4CPedS3_",
    "_ZN18CGroupEventHandler28ComputeHassleSexyPedResponseEP9CPedGroupP4CPedS3_") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 168; i < 176; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_22,
    "_ZN18CGroupEventHandler30ComputeKillPlayerBasicResponseEP9CPedGroupP4CPedS3_h",
    "_ZN18CGroupEventHandler21ComputeResponseGatherERK6CEventP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler21IsKillTaskAppropriateEP9CPedGroupP4CPed",
    "_ZN18CGroupEventHandler28ComputeWalkAlongsideResponseEP9CPedGroupP4CPedS3_",
    "_ZNK16CPedIntelligence11GetTaskSwimEv",
    "_ZNK16CPedIntelligence14GetTaskJetPackEv",
    "_ZNK16CPedIntelligence12GetTaskClimbEv",
    "_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 176; i < 184; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_23,
    "_ZNK16CPedIntelligence22CanSeeEntityWithLightsEPK7CEntityb",
    "_ZN16CPedIntelligence32FindRespectedFriendInInformRangeEv",
    "_ZNK16CPedIntelligence8RespectsERK4CPed",
    "_ZNK16CPedIntelligence14FindTaskByTypeEi",
    "_ZN16CPedIntelligenceC1EP4CPed",
    "_ZN16CPedIntelligenceC2EP4CPed",
    "_ZN16CPedIntelligenceD1Ev",
    "_ZN16CPedIntelligenceD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 184; i < 192; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_24,
    "_ZNK16CPedIntelligence16IsInHearingRangeERK7CVector",
    "_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector",
    "_ZNK16CPedIntelligence15IsInSeeingRangeEP7CEntity",
    "_ZNK16CPedIntelligence19IsRespondingToEventEi",
    "_ZN16CPedIntelligence19AddTaskPhysResponseEP5CTaskb",
    "_ZN16CPedIntelligence24AddTaskEventResponseTempEP5CTaskb",
    "_ZN16CPedIntelligence27AddTaskEventResponseNonTempEP5CTaskb",
    "_ZN16CPedIntelligence26AddTaskPrimaryMaybeInGroupEP5CTaskb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 192; i < 200; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_25,
    "_ZNK16CPedIntelligence15GetTaskFightingEv",
    "_ZNK16CPedIntelligence13GetTaskUseGunEv",
    "_ZNK16CPedIntelligence12GetTaskThrowEv",
    "_ZNK16CPedIntelligence11GetTaskHoldEb",
    "_ZNK16CPedIntelligence11GetTaskDuckEb",
    "_ZNK16CPedIntelligence12GetTaskInAirEv",
    "_ZNK16CPedIntelligence17GetUsingParachuteEv",
    "_ZN16CPedIntelligence20SetTaskDuckSecondaryEt") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 200; i < 208; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_26,
    "_ZN16CPedIntelligence22ClearTaskDuckSecondaryEv",
    "_ZN16CPedIntelligence10ClearTasksEbb",
    "_ZN16CPedIntelligence16FlushImmediatelyEb",
    "_ZN16CPedIntelligence12ProcessFirstEv",
    "_ZN16CPedIntelligence20ProcessStaticCounterEv",
    "_ZN16CPedIntelligence7ProcessEv",
    "_ZN16CPedIntelligence25LookAtInterestingEntitiesEv",
    "_ZN16CPedIntelligence19ProcessAfterProcColEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 208; i < 216; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_27,
    "_ZN16CPedIntelligence19ProcessEventHandlerEv",
    "_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed",
    "_ZNK16CPedIntelligence14IsThreatenedByERK4CPed",
    "_ZN16CPedIntelligence21IsInACarOrEnteringOneEv",
    "_ZN16CPedIntelligence10AreFriendsERK4CPedS2_",
    "_ZNK16CPedIntelligence25IsPedGoingSomewhereOnFootEv",
    "_ZN16CPedIntelligence17FlushIntelligenceEv",
    "_ZN16CPedIntelligence18TestForStealthKillEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 216; i < 224; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_28,
    "_ZN16CPedIntelligence20AddInterestingEntityEP7CEntity",
    "_ZN16CPedIntelligence23RemoveInterestingEntityEP7CEntity",
    "_ZN16CPedIntelligence28RemoveAllInterestingEntitiesEv",
    "_ZN16CPedIntelligence20IsPedGoingForCarDoorEv",
    "_ZN16CPedIntelligence39SortAndStaggerAllPedsEventScannerTimersEv",
    "_ZN16CPedIntelligencenwEm",
    "_ZN16CPedIntelligencenwEmi",
    "_ZN16CPedIntelligencedlEPv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 224; i < 232; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_29,
    "_ZN16CPedIntelligencedlEPvi",
    "_ZN10CPlayerPedC1Eib",
    "_ZN10CPlayerPedC2Eib",
    "_ZN10CPlayerPed15SetInitialStateEb",
    "_ZN10CPlayerPedD1Ev",
    "_ZN10CPlayerPedD2Ev",
    "_ZN10CPlayerPed14SetupPlayerPedEi",
    "_ZN10CPlayerPed15RemovePlayerPedEi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 232; i < 240; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_30,
    "_ZN10CPlayerPed19DeactivatePlayerPedEi",
    "_ZN10CPlayerPed19ReactivatePlayerPedEi",
    "_ZN10CPlayerPed15SetRealMoveAnimEv",
    "_ZN10CPlayerPed31TellGroupToStartFollowingPlayerEbbb",
    "_ZN10CPlayerPed16GetPadFromPlayerEv",
    "_ZN10CPlayerPed21CanPlayerStartMissionEv",
    "_ZN10CPlayerPed18HandlePlayerBreathEbf",
    "_ZN10CPlayerPed25Clear3rdPersonMouseTargetEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 240; i < 248; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_31,
    "_ZN10CPlayerPed18HandleSprintEnergyEbf",
    "_ZN10CPlayerPed17ClearWeaponTargetEv",
    "_ZN10CPlayerPed19ProcessWeaponSwitchEP4CPad",
    "_ZN10CPlayerPed17ProcessAnimGroupsEv",
    "_ZN10CPlayerPed21ProcessGroupBehaviourEP4CPad",
    "_ZNK10CPlayerPed8IsHiddenEv",
    "_ZN10CPlayerPed16ReApplyMoveAnimsEv",
    "_ZN10CPlayerPed22GetButtonSprintResultsE11eSprintType") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 248; i < 256; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_32,
    "_ZN10CPlayerPed23DoesPlayerWantNewWeaponE11eWeaponTypeb",
    "_ZN10CPlayerPed23MakeChangesForNewWeaponEi",
    "_ZN10CPlayerPed27PickWeaponAllowedFor2PlayerEv",
    "_ZN10CPlayerPed23UpdateCameraWeaponModesEP4CPad",
    "_ZN10CPlayerPed23MakeChangesForNewWeaponE11eWeaponType",
    "_ZN10CPlayerPed23GetWeaponRadiusOnScreenEv",
    "_ZN10CPlayerPed21FindSprayableBuildingEv",
    "_ZN10CPlayerPed22FindWeaponLockOnTargetEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 256; i < 264; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_33,
    "_ZN10CPlayerPed20CanIKReachThisTargetE7CVectorP7CWeaponb",
    "_ZN10CPlayerPed14EvaluateTargetEP7CEntityPS1_Pfffb",
    "_ZN10CPlayerPed18FindTargetPriorityEP7CEntity",
    "_ZN10CPlayerPed26FindNextWeaponLockOnTargetEP7CEntityb",
    "_ZN10CPlayerPed26EvaluateNeighbouringTargetEP7CEntityPS1_Pfffb",
    "_ZN10CPlayerPed17HandleTapToTargetEffb",
    "_ZN10CPlayerPed20HandleMeleeTargetingEv",
    "_ZN10CPlayerPed24DoesTargetHaveToBeBrokenEP7CEntityP7CWeapon") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 264; i < 272; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_34,
    "_ZN10CPlayerPed27Compute3rdPersonMouseTargetEb",
    "_ZN10CPlayerPed6BustedEv",
    "_ZN10CPlayerPed14SetWantedLevelEi",
    "_ZN10CPlayerPed20SetWantedLevelNoDropEi",
    "_ZN10CPlayerPed16CheatWantedLevelEi",
    "_ZN10CPlayerPed25KeepAreaAroundPlayerClearEv",
    "_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv",
    "_ZN10CPlayerPed17DoStuffToGoOnFireEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 272; i < 280; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_35,
    "_ZN10CPlayerPed15ClearAdrenalineEv",
    "_ZN10CPlayerPed23SetPlayerMoveBlendRatioEP7CVector",
    "_ZN10CPlayerPed15FindPedToAttackEv",
    "_ZN10CPlayerPed18DisbandPlayerGroupEv",
    "_ZN10CPlayerPed23MakeThisPedJoinOurGroupEP4CPed",
    "_ZN10CPlayerPed24ForceGroupToAlwaysFollowEb",
    "_ZN10CPlayerPed23ForceGroupToNeverFollowEb",
    "_ZN10CPlayerPed28PlayerHasJustAttackedSomeoneEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 280; i < 288; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_36,
    "_ZN10CPlayerPed19PlayerWantsToAttackEv",
    "_ZN10CPlayerPed36MakeGroupRespondToPlayerTakingDamageERK12CEventDamage",
    "_ZN10CPlayerPed24MakePlayerGroupDisappearEv",
    "_ZN10CPlayerPed23MakePlayerGroupReappearEv",
    "_ZN10CPlayerPed17ResetSprintEnergyEv",
    "_ZN10CPlayerPed19ControlButtonSprintE11eSprintType",
    "_ZN10CPlayerPed17ResetPlayerBreathEv",
    "_ZN11CPopulation6UpdateEb") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 288; i < 296; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_37,
    "_ZN11CPopulation27RemovePedsIfThePoolGetsFullEv",
    "_ZN11CPopulation25PedCreationDistMultiplierEv",
    "_ZN11CPopulation12ManageObjectEP7CObjectRK7CVector",
    "_ZN11CPopulation20ConvertToDummyObjectEP7CObject",
    "_ZN11CPopulation19ConvertToRealObjectEP12CDummyObject",
    "_ZN11CPopulation9ManagePedEP4CPedRK7CVector",
    "_ZN11CPopulation9RemovePedEP4CPed",
    "_ZN11CPopulation35FindNumberOfPedsWeCanPlaceOnBenchesEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 296; i < 304; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_38,
    "_ZN11CPopulation32FindPedDensityMultiplierCullZoneEv",
    "_ZN11CPopulation19RemoveAllRandomPedsEv",
    "_ZN11CPopulation31ConvertAllObjectsToDummyObjectsEv",
    "_ZN11CPopulation21TestSafeForRealObjectEP12CDummyObject",
    "_ZN11CPopulation22TestRoomForDummyObjectEP7CObject",
    "_ZN11CPopulation31ChooseCivilianCoupleOccupationsERiS0_",
    "_ZN11CPopulation16PlaceGangMembersE8ePedTypeiRK7CVector",
    "_ZN11CPopulation11IsSkateableERK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 304; i < 312; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_39,
    "_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb",
    "_ZN11CPopulation22AddDeadPedInFrontOfCarERK7CVectorP8CVehicle",
    "_ZN11CPopulation21ArePedStatsCompatibleEii",
    "_ZN11CPopulation32PedMICanBeCreatedAtThisAttractorEiPc",
    "_ZN11CPopulation24ChooseCivilianOccupationEbbiiibbbPc",
    "_ZN11CPopulation34ChooseCivilianOccupationForVehicleEbP8CVehicle",
    "_ZN11CPopulation20ChooseGangOccupationEi",
    "_ZN11CPopulation35FindSpecificDriverModelForCar_ToUseEi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 312; i < 320; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_40,
    "_ZN11CPopulation14UpdatePedCountEP4CPedh",
    "_ZN11CPopulation30PlaceMallPedsAsStationaryGroupERK7CVectori",
    "_ZN11CPopulation30LoadSpecificDriverModelsForCarEi",
    "_ZN11CPopulation32RemoveSpecificDriverModelsForCarEi",
    "_ZN11CPopulation27IsCorrectTimeOfDayForEffectEPK9C2dEffect",
    "_ZN11CPopulation11PickGangCarEi",
    "_ZN11CPopulation20PickRiotRoadBlockCarEv",
    "_ZN11CPopulation25FindCarMultiplierMotorwayEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 320; i < 328; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_41,
    "_ZN4CPed14ProcessControlEv",
    "_ZN4CPed20ShoulderBoneRotationEP7RpClump",
    "_ZN4CPed9PreRenderEv",
    "_ZN4CPed18PreRenderAfterTestEv",
    "_ZN4CPed6RenderEv",
    "_ZN4CPed14KillPedWithCarEP8CVehiclefb",
    "_ZN16CPedIntelligence21ProcessAfterPreRenderEv",
    "_ZN10CPlayerPed14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 328; i < 336; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_42,
    "_ZN10CPlayerPed22DisplayTargettingDebugEv",
    "_ZNK10CPlayerPed30DrawTriangleForMouseRecruitPedEv",
    "_ZN11CPopulation10InitialiseEv",
    "_ZN11CPopulation16ManagePopulationEv",
    "_ZN11CPopulation25GeneratePedsAtStartOfGameEv",
    "_ZN11CPopulation15AddToPopulationEffff",
    "_ZN11CPopulation24GeneratePedsAtAttractorsE7CVectorffffii",
    "_ZN11CPopulation19ManageAllPopulationEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 336; i < 344; ++i)
        runEntry(c, kEntries[i], g);
}

DT_TEST(ped_wave12, ped_w12_43,
    "_ZN11CPopulation11PlaceCoupleE8ePedTypeiS0_i7CVector",
    "_ZN11CPopulation20CreateWaitingCoppersE7CVectorf",
    "_ZN11CPopulation11AddPedInCarEP8CVehiclebiibb",
    "_ZN11CPopulation16PopulateInteriorEi7CVector",
    "_ZN11CPopulation17AddPedAtAttractorEiP9C2dEffect7CVectorP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 344; i < 349; ++i)
        runEntry(c, kEntries[i], g);
}

