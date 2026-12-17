// Differential A/B wave 7: Tasks constructor family (C1/C2).
//
// Why this group: at HEAD 3344e38 the ledger has 10,850 symbols
// with no DT_TEST coverage (7,415 covered, 6,341 verified).
// Tasks is still the largest uncovered subsystem (1,977); wave 6
// took its destructor slice, and the constructor family is the
// next largest isolated slice in it: 342 uncovered C1/C2 symbols
// (172 distinct signatures). Auditing every ctor body in
// source/game/Task/*.cpp shows they only store scalar/pointer
// fields, zero embedded timers, and -- gated on a non-null
// entity pointer -- call CEntity::RegisterReference; almost none
// dereference their CPed*/CVehicle*/CEntity* argument (the few
// that do read fixed offsets: ped type +0x720, vehicle velocity
// +0x68, towel byte +0x1A0, entity flags +0x28). This file calls
// 338 of the 342.
//
// Strategy (same fake-pool / seeded-global patterns as
// test_tasks.cpp, test_events.cpp and test_wave6.cpp):
//  - Generic ABI driver: argument kinds per entry (table below,
//    generated from ledger demangled signatures). Integer/pointer
//    args go in x-registers, float args in s-registers, CVector/
//    RwV3d by value as 3 s-registers (AAPCS64 assigns the two
//    classes independently, so one declared prototype with the
//    integer args first and the float args last reproduces every
//    signature here; the widest, CTaskSimpleRunNamedAnim, spills
//    its last two integer args to the stack, which the prototype
//    also reproduces). No signature needs >8 float slots or
//    splits an HFA across registers/stack (checked in ledger).
//  - Object on a 0x400 pattern buffer (uninitialised-field quirks
//    keep the pattern, identically on both sides; guard bytes
//    past the object are compared too). Return value must be the
//    object pointer on both sides.
//  - 4 iterations: entity/utility/group/other pointers null,
//    then a shared zeroed fake entity (0x1000, matrix null,
//    pReferences +0x38 null, position/velocity/type fields set),
//    so RegisterReference runs against a fake
//    CReferences::pEmptyList node list installed per side
//    (nodes compared as indices / object offsets). Scalars are
//    small (0..5, so table-index/enum/seat args stay in range),
//    floats and vectors vary per iteration and argument slot,
//    strings are short distinct buffers (strcpy ctors), route
//    inputs are hand-built 2-point CPointRoute/CPatrolRoute.
//  - Route-allocating ctors (Follow{Node,Point,Patrol}Route,
//    FollowPedFootsteps, DrivePointRoute, WalkRound*) get fake
//    CPools point/node/patrol route pools per side (strides
//    0x64/0x24/0x1A4); pool storage/flags/freeIndex compared,
//    stored route pointers normalised to pool offsets.
//  - CTimer::m_snTimeInMilliseconds / m_FrameCounter /
//    ms_fTimeStep seeded identically on both sides and restored;
//    rand() reseeded before each side (RandomDir/RandomDuration
//    ctors). Animation-block lookups (RunNamedAnim, Sunbathe,
//    PlayerOnFoot) run against the empty anim table both
//    libraries start with, returning null/-1 on both sides.
//  - Object bytes compared excluding the vtable lane at +0x00.
//    Other 8-byte lanes that hold a per-library pointer (inline
//    member vtable, near the called function) or a heap clone
//    (CTaskSimpleCarDrive's utility copy, whose 0x1C bytes are
//    compared) are normalised to a marker; lanes holding the
//    shared fake buffers must match exactly, so a swapped
//    entity/utility/group field still fails.
//  - Cases split to <=8 symbols so one crash blocks <=8.
//
// Honest scope: fake-entity fields are zero except the offsets
// above, so ctor branches on live ped/vehicle state beyond
// those reads are not exercised; CTaskComplexStareAtPed's
// IsEntityPointerValid sees a type-0 entity and stores null on
// both sides. Null CVector const* is exercised, null route /
// string arguments are not (the bodies dereference them
// unconditionally).
//
// NOT covered here (4 symbols, stay `reversed`):
//  - CTaskAllocatorPlayerCommandAttack C1/C2 and
//    CTaskComplexGangFollower C1/C2: ctors call
//    FindPlayerPed() unconditionally (live player state, same
//    exclusion as wave 6's CTaskComplexProstituteSolicit dtor).
#include "../framework.h"

#include <cstdlib>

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

// Fake CPool (storage +0x00, flags +0x08, size +0x10,
// freeIndex +0x14), same layout as test_wave6.cpp.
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
    // Offset of p inside this pool's storage, or -1.
    long offsetOf(uint64_t p) const {
        const uint64_t base = reinterpret_cast<uint64_t>(storage);
        if (p >= base && p < base + sizeof storage)
            return static_cast<long>(p - base);
        return -1;
    }
};

// Seeded globals + fake pools + reference-node lists, installed
// for one case and restored afterwards (test_events.cpp pattern).
struct Guards {
    FakePool<0x64> pointO, pointR;
    FakePool<0x24> nodeO, nodeR;
    FakePool<0x1A4> patrolO, patrolR;
    struct RefNode { void* next; void* ref; };
    RefNode nodesO[64], nodesR[64];
    void** refSlotO = nullptr;
    void** refSlotR = nullptr;
    void* refSavedO = nullptr;
    void* refSavedR = nullptr;
    uint32_t* timeO = nullptr;
    uint32_t* timeR = nullptr;
    uint32_t* frameO = nullptr;
    uint32_t* frameR = nullptr;
    float* stepO = nullptr;
    float* stepR = nullptr;
    uint32_t timeSavedO = 0, timeSavedR = 0;
    uint32_t frameSavedO = 0, frameSavedR = 0;
    float stepSavedO = 0, stepSavedR = 0;

    bool install(dt::Ctx& c) {
        bool ok = pointO.install(c, "_ZN6CPools18ms_pPointRoutePoolE", true) &&
                  pointR.install(c, "_ZN6CPools18ms_pPointRoutePoolE", false) &&
                  nodeO.install(c, "_ZN6CPools17ms_pNodeRoutePoolE", true) &&
                  nodeR.install(c, "_ZN6CPools17ms_pNodeRoutePoolE", false) &&
                  patrolO.install(c, "_ZN6CPools19ms_pPatrolRoutePoolE", true) &&
                  patrolR.install(c, "_ZN6CPools19ms_pPatrolRoutePoolE", false);
        refSlotO = c.orig<void**>("_ZN11CReferences10pEmptyListE");
        refSlotR = c.rev<void**>("_ZN11CReferences10pEmptyListE");
        timeO = c.orig<uint32_t*>("_ZN6CTimer22m_snTimeInMillisecondsE");
        timeR = c.rev<uint32_t*>("_ZN6CTimer22m_snTimeInMillisecondsE");
        frameO = c.orig<uint32_t*>("_ZN6CTimer14m_FrameCounterE");
        frameR = c.rev<uint32_t*>("_ZN6CTimer14m_FrameCounterE");
        stepO = c.orig<float*>("_ZN6CTimer12ms_fTimeStepE");
        stepR = c.rev<float*>("_ZN6CTimer12ms_fTimeStepE");
        if (!refSlotO || !refSlotR || !timeO || !timeR || !frameO ||
            !frameR || !stepO || !stepR) {
            c.check(false, "wave7 globals");
            return false;
        }
        refSavedO = *refSlotO;
        refSavedR = *refSlotR;
        timeSavedO = *timeO;
        timeSavedR = *timeR;
        frameSavedO = *frameO;
        frameSavedR = *frameR;
        stepSavedO = *stepO;
        stepSavedR = *stepR;
        return ok;
    }
    // Identical starting state for one call on one side.
    void resetSide(bool origSide, int iter) {
        if (origSide) {
            pointO.reset(0x31);
            nodeO.reset(0x47);
            patrolO.reset(0x59);
            link(nodesO);
            *refSlotO = &nodesO[0];
            *timeO = 100000u + iter * 1111u;
            *frameO = 777u + iter;
            *stepO = 0.5f;
        } else {
            pointR.reset(0x31);
            nodeR.reset(0x47);
            patrolR.reset(0x59);
            link(nodesR);
            *refSlotR = &nodesR[0];
            *timeR = 100000u + iter * 1111u;
            *frameR = 777u + iter;
            *stepR = 0.5f;
        }
    }
    static void link(RefNode* nodes) {
        for (int i = 0; i < 64; ++i) {
            nodes[i].next = i + 1 < 64 ? static_cast<void*>(&nodes[i + 1])
                                       : nullptr;
            nodes[i].ref = nullptr;
        }
    }
    ~Guards() {
        pointO.restore(); pointR.restore();
        nodeO.restore(); nodeR.restore();
        patrolO.restore(); patrolR.restore();
        if (refSlotO) *refSlotO = refSavedO;
        if (refSlotR) *refSlotR = refSavedR;
        if (timeO) *timeO = timeSavedO;
        if (timeR) *timeR = timeSavedR;
        if (frameO) *frameO = frameSavedO;
        if (frameR) *frameR = frameSavedR;
        if (stepO) *stepO = stepSavedO;
        if (stepR) *stepR = stepSavedR;
    }
};

// Shared fake inputs, reset identically before each side.
alignas(16) unsigned char g_entity[0x1000];
alignas(16) unsigned char g_utility[0x40];
alignas(16) unsigned char g_other[0x400]; // group / anim / misc ptr
float g_vec[3];
char g_str[2][32];
alignas(16) unsigned char g_pointRoute[0x64];
alignas(16) unsigned char g_patrolRoute[0x1A4];

void resetInputs(int iter) {
    std::memset(g_entity, 0, sizeof g_entity);
    // Position (matrix null: +0x08), vehicle velocity +0x68,
    // ped type +0x720, state byte +0x548: the fixed offsets
    // ctor bodies read (see header).
    const float p = 1.0f + iter;
    put<float>(g_entity, 0x08, p);
    put<float>(g_entity, 0x0C, p + 1.0f);
    put<float>(g_entity, 0x10, p + 2.0f);
    put<float>(g_entity, 0x68, 3.0f + iter);
    put<float>(g_entity, 0x6C, 4.0f);
    put<float>(g_entity, 0x70, 0.0f);
    put<int>(g_entity, 0x720, iter == 2 ? 5 : 0);
    std::memset(g_utility, 0, sizeof g_utility);
    put<int>(g_utility, 0x14, 3); // door/seat fields CarDrive clones
    put<int>(g_utility, 0x18, 1);
    std::memset(g_other, 0, sizeof g_other);
    g_vec[0] = 1.5f + iter;
    g_vec[1] = -2.25f;
    g_vec[2] = 0.75f * (iter + 1);
    std::snprintf(g_str[0], sizeof g_str[0], "w7anim%d", iter);
    std::snprintf(g_str[1], sizeof g_str[1], "w7grp%d", iter);
    std::memset(g_pointRoute, 0, sizeof g_pointRoute);
    put<int>(g_pointRoute, 0, 2); // m_iRouteSize, points at +0x04
    const float pts[6] = {1, 2, 3, 4, 5, 6};
    std::memcpy(g_pointRoute + 4, pts, sizeof pts);
    std::memset(g_patrolRoute, 0, sizeof g_patrolRoute);
    put<int>(g_patrolRoute, 0, 2);
    for (int i = 0; i < 2; ++i) { // CAnimNameDescriptor[8] at +0x04
        unsigned char* d = g_patrolRoute + 4 + i * 0x28;
        std::snprintf(reinterpret_cast<char*>(d), 24, "w7pa%d", i);
        std::snprintf(reinterpret_cast<char*>(d + 0x18), 16, "w7pg%d", i);
        float* pt = reinterpret_cast<float*>(g_patrolRoute + 0x144 + i * 12);
        pt[0] = 7.0f + i;
        pt[1] = 8.0f;
        pt[2] = 9.0f;
    }
}

struct Entry {
    const char* sym;
    const char* kinds; // I B F V R r S E U G P T X, see header
};

using CtorFn = void* (*)(void*, uint64_t, uint64_t, uint64_t, uint64_t,
                         uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                         uint64_t, float, float, float, float, float,
                         float, float, float);

// Compare object buffers, normalising per-library / heap / pool
// pointer lanes (see header). fnO/fnR anchor the library ranges.
void expectObj(dt::Ctx& c, const unsigned char* o, const unsigned char* r,
               size_t n, const void* fnO, const void* fnR, Guards& g,
               const char* what) {
    static unsigned char ob[0x400], rb[0x400];
    std::memcpy(ob, o, n);
    std::memcpy(rb, r, n);
    std::memset(ob, 0, 8); // vtable lane
    std::memset(rb, 0, 8);
    const uint64_t fo = reinterpret_cast<uint64_t>(fnO);
    const uint64_t fr = reinterpret_cast<uint64_t>(fnR);
    for (size_t off = 8; off + 8 <= n; off += 8) {
        const uint64_t a = get<uint64_t>(ob, off);
        const uint64_t b = get<uint64_t>(rb, off);
        if (a == b || !ptrLike(a) || !ptrLike(b)) continue;
        long pa = g.pointO.offsetOf(a), pb = g.pointR.offsetOf(b);
        if (pa < 0) { pa = g.nodeO.offsetOf(a); pb = g.nodeR.offsetOf(b); }
        if (pa < 0) { pa = g.patrolO.offsetOf(a); pb = g.patrolR.offsetOf(b); }
        if (pa >= 0 && pa == pb) {
            put<uint64_t>(ob, off, 0xB001);
            put<uint64_t>(rb, off, 0xB001);
            continue;
        }
        const bool nearO = a > fo - 0x8000000 && a < fo + 0x8000000;
        const bool nearR = b > fr - 0x8000000 && b < fr + 0x8000000;
        if (nearO && nearR) { // inline member vtable
            put<uint64_t>(ob, off, 0xB002);
            put<uint64_t>(rb, off, 0xB002);
        } else if (!nearO && !nearR) { // heap clone (utility copy)
            c.expectMem(reinterpret_cast<const void*>(a),
                        reinterpret_cast<const void*>(b), 0x1C, what);
            put<uint64_t>(ob, off, 0xB003);
            put<uint64_t>(rb, off, 0xB003);
        }
    }
    c.expectMem(ob, rb, n, what);
}

void runEntry(dt::Ctx& c, const Entry& e, Guards& g) {
    CtorFn o, r;
    if (!c.pair(e.sym, o, r)) return;
    static const int kInt[4] = {0, 1, 3, 2};
    static const float kFloat[4] = {0.0f, 1.5f, -2.25f, 0.5f};
    for (int iter = 0; iter < 4; ++iter) {
        alignas(16) unsigned char obj[2][0x400];
        unsigned char entSnap[2][0x1000];
        long nodeNext[2][64];
        long nodeRef[2][64];
        void* ret[2];
        for (int side = 0; side < 2; ++side) {
            g.resetSide(side == 0, iter);
            resetInputs(iter);
            fillPat(obj[side], sizeof obj[side], 0x23 + iter);
            uint64_t u[10] = {};
            float f[8] = {};
            int xi = 0, sf = 0;
            const bool fakePtr = iter == 1 || iter == 2;
            for (int pos = 0; e.kinds[pos]; ++pos) {
                switch (e.kinds[pos]) {
                case 'I': u[xi++] = static_cast<uint64_t>(kInt[iter] + pos % 3); break;
                case 'B': u[xi++] = (iter + pos) & 1; break;
                case 'F': f[sf++] = kFloat[iter] + 0.25f * pos; break;
                case 'V':
                    f[sf++] = 1.0f + iter + pos;
                    f[sf++] = -2.0f - pos;
                    f[sf++] = 0.5f * (iter + 1);
                    break;
                case 'R': u[xi++] = reinterpret_cast<uint64_t>(g_vec); break;
                case 'r':
                    u[xi++] = fakePtr ? reinterpret_cast<uint64_t>(g_vec) : 0;
                    break;
                case 'S':
                    u[xi++] = reinterpret_cast<uint64_t>(g_str[pos & 1]);
                    break;
                case 'E':
                    u[xi++] = fakePtr ? reinterpret_cast<uint64_t>(g_entity) : 0;
                    break;
                case 'U':
                    u[xi++] = fakePtr ? reinterpret_cast<uint64_t>(g_utility) : 0;
                    break;
                case 'G':
                case 'X':
                    u[xi++] = fakePtr ? reinterpret_cast<uint64_t>(g_other) : 0;
                    break;
                case 'P':
                    u[xi++] = reinterpret_cast<uint64_t>(g_pointRoute);
                    break;
                case 'T':
                    u[xi++] = reinterpret_cast<uint64_t>(g_patrolRoute);
                    break;
                default: u[xi++] = 0; break;
                }
            }
            std::srand(4242 + iter);
            CtorFn fn = side == 0 ? o : r;
            ret[side] = fn(obj[side], u[0], u[1], u[2], u[3], u[4], u[5],
                           u[6], u[7], u[8], u[9], f[0], f[1], f[2], f[3],
                           f[4], f[5], f[6], f[7]);
            std::memcpy(entSnap[side], g_entity, sizeof g_entity);
            Guards::RefNode* nodes = side == 0 ? g.nodesO : g.nodesR;
            for (int i = 0; i < 64; ++i) {
                const uint64_t nx = reinterpret_cast<uint64_t>(nodes[i].next);
                const uint64_t base = reinterpret_cast<uint64_t>(nodes);
                nodeNext[side][i] =
                    nx >= base && nx < base + 64 * sizeof(Guards::RefNode)
                        ? static_cast<long>((nx - base) / sizeof(Guards::RefNode))
                        : -1;
                const uint64_t rf = reinterpret_cast<uint64_t>(nodes[i].ref);
                const uint64_t obase = reinterpret_cast<uint64_t>(obj[side]);
                nodeRef[side][i] =
                    rf >= obase && rf < obase + sizeof obj[side]
                        ? static_cast<long>(rf - obase)
                        : -1;
            }
            // pReferences head (+0x38) as node index.
            const uint64_t head = get<uint64_t>(entSnap[side], 0x38);
            const uint64_t nbase = reinterpret_cast<uint64_t>(nodes);
            put<uint64_t>(entSnap[side], 0x38,
                          head >= nbase &&
                                  head < nbase + 64 * sizeof(Guards::RefNode)
                              ? 0xC000 + (head - nbase) / sizeof(Guards::RefNode)
                              : head);
        }
        c.check(ret[0] == obj[0] && ret[1] == obj[1], e.sym);
        expectObj(c, obj[0], obj[1], sizeof obj[0],
                  reinterpret_cast<const void*>(o),
                  reinterpret_cast<const void*>(r), g, e.sym);
        c.expectMem(entSnap[0], entSnap[1], sizeof entSnap[0], e.sym);
        c.expectMem(nodeNext[0], nodeNext[1], sizeof nodeNext[0], e.sym);
        c.expectMem(nodeRef[0], nodeRef[1], sizeof nodeRef[0], e.sym);
        c.expectMem(g.pointO.storage, g.pointR.storage,
                    sizeof g.pointO.storage, e.sym);
        c.expectMem(g.nodeO.storage, g.nodeR.storage,
                    sizeof g.nodeO.storage, e.sym);
        c.expectMem(g.patrolO.storage, g.patrolR.storage,
                    sizeof g.patrolO.storage, e.sym);
        c.expectMem(g.pointO.flags, g.pointR.flags, sizeof g.pointO.flags,
                    e.sym);
        c.expectEq<int>(g.pointO.pool.freeIndex, g.pointR.pool.freeIndex,
                        e.sym);
        c.expectEq<int>(g.nodeO.pool.freeIndex, g.nodeR.pool.freeIndex,
                        e.sym);
        c.expectEq<int>(g.patrolO.pool.freeIndex, g.patrolR.pool.freeIndex,
                        e.sym);
    }
}

const Entry kEntries[] = {
    {"_ZN20CTaskAllocatorAttackC1EP4CPediS1_", "EIE"}, // CTaskAllocatorAttack::CTaskAllocatorAttack(CPed*, int, CPed*)
    {"_ZN20CTaskAllocatorAttackC2EP4CPediS1_", "EIE"}, // CTaskAllocatorAttack::CTaskAllocatorAttack(CPed*, int, CPed*)
    {"_ZN24CTaskAllocatorKillOnFootC1EP4CPedi", "EI"}, // CTaskAllocatorKillOnFoot::CTaskAllocatorKillOnFoot(CPed*, int)
    {"_ZN24CTaskAllocatorKillOnFootC2EP4CPedi", "EI"}, // CTaskAllocatorKillOnFoot::CTaskAllocatorKillOnFoot(CPed*, int)
    {"_ZN30CTaskAllocatorKillThreatsBasicC1EP4CPed", "E"}, // CTaskAllocatorKillThreatsBasic::CTaskAllocatorKillThreatsBasic(CPed*)
    {"_ZN30CTaskAllocatorKillThreatsBasicC2EP4CPed", "E"}, // CTaskAllocatorKillThreatsBasic::CTaskAllocatorKillThreatsBasic(CPed*)
    {"_ZN32CTaskAllocatorKillThreatsDrivebyC1EP4CPed", "E"}, // CTaskAllocatorKillThreatsDriveby::CTaskAllocatorKillThreatsDriveby(CPed*)
    {"_ZN32CTaskAllocatorKillThreatsDrivebyC2EP4CPed", "E"}, // CTaskAllocatorKillThreatsDriveby::CTaskAllocatorKillThreatsDriveby(CPed*)
    {"_ZN21CTaskComplexArrestPedC1EP4CPed", "E"}, // CTaskComplexArrestPed::CTaskComplexArrestPed(CPed*)
    {"_ZN21CTaskComplexArrestPedC2EP4CPed", "E"}, // CTaskComplexArrestPed::CTaskComplexArrestPed(CPed*)
    {"_ZN32CTaskComplexAttractorPartnerWaitC1EbPK19CScriptedEffectPair", "BX"}, // CTaskComplexAttractorPartnerWait::CTaskComplexAttractorPartnerWait(bool, CScriptedEffectPair const*)
    {"_ZN32CTaskComplexAttractorPartnerWaitC2EbPK19CScriptedEffectPair", "BX"}, // CTaskComplexAttractorPartnerWait::CTaskComplexAttractorPartnerWait(bool, CScriptedEffectPair const*)
    {"_ZN23CTaskComplexAvoidEntityC1EiP7CEntityRK7CVector", "IER"}, // CTaskComplexAvoidEntity::CTaskComplexAvoidEntity(int, CEntity*, CVector const&)
    {"_ZN23CTaskComplexAvoidEntityC2EiP7CEntityRK7CVector", "IER"}, // CTaskComplexAvoidEntity::CTaskComplexAvoidEntity(int, CEntity*, CVector const&)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWanderingC1EP4CPedRK7CVectori", "ERI"}, // CTaskComplexAvoidOtherPedWhileWandering::CTaskComplexAvoidOtherPedWhileWandering(CPed*, CVector const&, int)
    {"_ZN39CTaskComplexAvoidOtherPedWhileWanderingC2EP4CPedRK7CVectori", "ERI"}, // CTaskComplexAvoidOtherPedWhileWandering::CTaskComplexAvoidOtherPedWhileWandering(CPed*, CVector const&, int)
    {"_ZN22CTaskComplexBeInCoupleC1EP4CPedhhhf", "EBBBF"}, // CTaskComplexBeInCouple::CTaskComplexBeInCouple(CPed*, unsigned char, unsigned char, unsigned char, float)
    {"_ZN22CTaskComplexBeInCoupleC2EP4CPedhhhf", "EBBBF"}, // CTaskComplexBeInCouple::CTaskComplexBeInCouple(CPed*, unsigned char, unsigned char, unsigned char, float)
    {"_ZN20CTaskComplexCarDriveC1EP8CVehicle", "E"}, // CTaskComplexCarDrive::CTaskComplexCarDrive(CVehicle*)
    {"_ZN20CTaskComplexCarDriveC2EP8CVehicle", "E"}, // CTaskComplexCarDrive::CTaskComplexCarDrive(CVehicle*)
    {"_ZN20CTaskComplexCarDriveC1EP8CVehiclefii", "EFII"}, // CTaskComplexCarDrive::CTaskComplexCarDrive(CVehicle*, float, int, int)
    {"_ZN20CTaskComplexCarDriveC2EP8CVehiclefii", "EFII"}, // CTaskComplexCarDrive::CTaskComplexCarDrive(CVehicle*, float, int, int)
    {"_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif", "EEIIF"}, // CTaskComplexCarDriveMission::CTaskComplexCarDriveMission(CVehicle*, CEntity*, int, int, float)
    {"_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif", "EEIIF"}, // CTaskComplexCarDriveMission::CTaskComplexCarDriveMission(CVehicle*, CEntity*, int, int, float)
    {"_ZN31CTaskComplexCarSlowBeDraggedOutC1EP8CVehicleib", "EIB"}, // CTaskComplexCarSlowBeDraggedOut::CTaskComplexCarSlowBeDraggedOut(CVehicle*, int, bool)
    {"_ZN31CTaskComplexCarSlowBeDraggedOutC2EP8CVehicleib", "EIB"}, // CTaskComplexCarSlowBeDraggedOut::CTaskComplexCarSlowBeDraggedOut(CVehicle*, int, bool)
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpC1EP8CVehiclei", "EI"}, // CTaskComplexCarSlowBeDraggedOutAndStandUp::CTaskComplexCarSlowBeDraggedOutAndStandUp(CVehicle*, int)
    {"_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpC2EP8CVehiclei", "EI"}, // CTaskComplexCarSlowBeDraggedOutAndStandUp::CTaskComplexCarSlowBeDraggedOutAndStandUp(CVehicle*, int)
    {"_ZN16CTaskComplexChatC1EhP4CPedis", "BEII"}, // CTaskComplexChat::CTaskComplexChat(unsigned char, CPed*, int, short)
    {"_ZN16CTaskComplexChatC2EhP4CPedis", "BEII"}, // CTaskComplexChat::CTaskComplexChat(unsigned char, CPed*, int, short)
    {"_ZN20CTaskComplexCopInCarC1EP8CVehicleP4CPedS3_b", "EEEB"}, // CTaskComplexCopInCar::CTaskComplexCopInCar(CVehicle*, CPed*, CPed*, bool)
    {"_ZN20CTaskComplexCopInCarC2EP8CVehicleP4CPedS3_b", "EEEB"}, // CTaskComplexCopInCar::CTaskComplexCopInCar(CVehicle*, CPed*, CPed*, bool)
    {"_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj", "EIII"}, // CTaskComplexDestroyCar::CTaskComplexDestroyCar(CVehicle*, unsigned int, unsigned int, unsigned int)
    {"_ZN22CTaskComplexDestroyCarC2EP8CVehiclejjj", "EIII"}, // CTaskComplexDestroyCar::CTaskComplexDestroyCar(CVehicle*, unsigned int, unsigned int, unsigned int)
    {"_ZN27CTaskComplexDestroyCarArmedC1EP8CVehiclejjj", "EIII"}, // CTaskComplexDestroyCarArmed::CTaskComplexDestroyCarArmed(CVehicle*, unsigned int, unsigned int, unsigned int)
    {"_ZN27CTaskComplexDestroyCarArmedC2EP8CVehiclejjj", "EIII"}, // CTaskComplexDestroyCarArmed::CTaskComplexDestroyCarArmed(CVehicle*, unsigned int, unsigned int, unsigned int)
    {"_ZN27CTaskComplexDestroyCarMeleeC1EP8CVehicle", "E"}, // CTaskComplexDestroyCarMelee::CTaskComplexDestroyCarMelee(CVehicle*)
    {"_ZN27CTaskComplexDestroyCarMeleeC2EP8CVehicle", "E"}, // CTaskComplexDestroyCarMelee::CTaskComplexDestroyCarMelee(CVehicle*)
    {"_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib", "IIIFFBBIB"}, // CTaskComplexDie::CTaskComplexDie(eWeaponType, AssocGroupId, AnimationId, float, float, bool, bool, int, bool)
    {"_ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib", "IIIFFBBIB"}, // CTaskComplexDie::CTaskComplexDie(eWeaponType, AssocGroupId, AnimationId, float, float, bool, bool, int, bool)
    {"_ZN26CTaskComplexDragPedFromCarC1EP4CPedi", "EI"}, // CTaskComplexDragPedFromCar::CTaskComplexDragPedFromCar(CPed*, int)
    {"_ZN26CTaskComplexDragPedFromCarC2EP4CPedi", "EI"}, // CTaskComplexDragPedFromCar::CTaskComplexDragPedFromCar(CPed*, int)
    {"_ZN26CTaskComplexDriveFireTruckC1EP8CVehicleP4CPedb", "EEB"}, // CTaskComplexDriveFireTruck::CTaskComplexDriveFireTruck(CVehicle*, CPed*, bool)
    {"_ZN26CTaskComplexDriveFireTruckC2EP8CVehicleP4CPedb", "EEB"}, // CTaskComplexDriveFireTruck::CTaskComplexDriveFireTruck(CVehicle*, CPed*, bool)
    {"_ZN27CTaskComplexDrivePointRouteC1EP8CVehicleRK11CPointRoutefiifi", "EPFIIFI"}, // CTaskComplexDrivePointRoute::CTaskComplexDrivePointRoute(CVehicle*, CPointRoute const&, float, int, int, float, int)
    {"_ZN27CTaskComplexDrivePointRouteC2EP8CVehicleRK11CPointRoutefiifi", "EPFIIFI"}, // CTaskComplexDrivePointRoute::CTaskComplexDrivePointRoute(CVehicle*, CPointRoute const&, float, int, int, float, int)
    {"_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVectorfiifi", "ERFIIFI"}, // CTaskComplexDriveToPoint::CTaskComplexDriveToPoint(CVehicle*, CVector const&, float, int, int, float, int)
    {"_ZN24CTaskComplexDriveToPointC2EP8CVehicleRK7CVectorfiifi", "ERFIIFI"}, // CTaskComplexDriveToPoint::CTaskComplexDriveToPoint(CVehicle*, CVector const&, float, int, int, float, int)
    {"_ZN29CTaskComplexEnterBoatAsDriverC1EP8CVehicle", "E"}, // CTaskComplexEnterBoatAsDriver::CTaskComplexEnterBoatAsDriver(CVehicle*)
    {"_ZN29CTaskComplexEnterBoatAsDriverC2EP8CVehicle", "E"}, // CTaskComplexEnterBoatAsDriver::CTaskComplexEnterBoatAsDriver(CVehicle*)
    {"_ZN20CTaskComplexEnterCarC2EP8CVehiclebbbb", "EBBBB"}, // CTaskComplexEnterCar::CTaskComplexEnterCar(CVehicle*, bool, bool, bool, bool)
    {"_ZN33CTaskComplexEnterCarAsDriverTimedC1EP8CVehiclei", "EI"}, // CTaskComplexEnterCarAsDriverTimed::CTaskComplexEnterCarAsDriverTimed(CVehicle*, int)
    {"_ZN33CTaskComplexEnterCarAsDriverTimedC2EP8CVehiclei", "EI"}, // CTaskComplexEnterCarAsDriverTimed::CTaskComplexEnterCarAsDriverTimed(CVehicle*, int)
    {"_ZN36CTaskComplexEnterCarAsPassengerTimedC1EP8CVehicleiib", "EIIB"}, // CTaskComplexEnterCarAsPassengerTimed::CTaskComplexEnterCarAsPassengerTimed(CVehicle*, int, int, bool)
    {"_ZN36CTaskComplexEnterCarAsPassengerTimedC2EP8CVehicleiib", "EIIB"}, // CTaskComplexEnterCarAsPassengerTimed::CTaskComplexEnterCarAsPassengerTimed(CVehicle*, int, int, bool)
    {"_ZN35CTaskComplexEnterCarAsPassengerWaitC1EP8CVehicleP4CPedbi", "EEBI"}, // CTaskComplexEnterCarAsPassengerWait::CTaskComplexEnterCarAsPassengerWait(CVehicle*, CPed*, bool, int)
    {"_ZN35CTaskComplexEnterCarAsPassengerWaitC2EP8CVehicleP4CPedbi", "EEBI"}, // CTaskComplexEnterCarAsPassengerWait::CTaskComplexEnterCarAsPassengerWait(CVehicle*, CPed*, bool, int)
    {"_ZN24CTaskComplexEvasiveCowerC1EP7CEntityRK7CVector", "ER"}, // CTaskComplexEvasiveCower::CTaskComplexEvasiveCower(CEntity*, CVector const&)
    {"_ZN24CTaskComplexEvasiveCowerC2EP7CEntityRK7CVector", "ER"}, // CTaskComplexEvasiveCower::CTaskComplexEvasiveCower(CEntity*, CVector const&)
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb", "EIRB"}, // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb", "EIRB"}, // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
    {"_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector", "ER"}, // CTaskComplexEvasiveStep::CTaskComplexEvasiveStep(CEntity*, CVector const&)
    {"_ZN23CTaskComplexEvasiveStepC2EP7CEntityRK7CVector", "ER"}, // CTaskComplexEvasiveStep::CTaskComplexEvasiveStep(CEntity*, CVector const&)
    {"_ZN18CTaskComplexFacialC1Ev", ""}, // CTaskComplexFacial::CTaskComplexFacial()
    {"_ZN18CTaskComplexFacialC2Ev", ""}, // CTaskComplexFacial::CTaskComplexFacial()
    {"_ZN24CTaskComplexFallAndGetUpC1Eii", "II"}, // CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(int, int)
    {"_ZN24CTaskComplexFallAndGetUpC2Eii", "II"}, // CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(int, int)
    {"_ZN27CTaskComplexFallAndStayDownC1Ei", "I"}, // CTaskComplexFallAndStayDown::CTaskComplexFallAndStayDown(int)
    {"_ZN27CTaskComplexFallAndStayDownC2Ei", "I"}, // CTaskComplexFallAndStayDown::CTaskComplexFallAndStayDown(int)
    {"_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif", "EBFIIIFIF"}, // CTaskComplexFleeAnyMeans::CTaskComplexFleeAnyMeans(CEntity*, bool, float, int, int, int, float, int, float)
    {"_ZN24CTaskComplexFleeAnyMeansC2EP7CEntitybfiiifif", "EBFIIIFIF"}, // CTaskComplexFleeAnyMeans::CTaskComplexFleeAnyMeans(CEntity*, bool, float, int, int, int, float, int, float)
    {"_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif", "EBFIIF"}, // CTaskComplexFleeEntity::CTaskComplexFleeEntity(CEntity*, bool, float, int, int, float)
    {"_ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif", "EBFIIF"}, // CTaskComplexFleeEntity::CTaskComplexFleeEntity(CEntity*, bool, float, int, int, float)
    {"_ZN24CTaskComplexFleeShootingC1EP7CEntitybfiiiif", "EBFIIIIF"}, // CTaskComplexFleeShooting::CTaskComplexFleeShooting(CEntity*, bool, float, int, int, int, int, float)
    {"_ZN24CTaskComplexFleeShootingC2EP7CEntitybfiiiif", "EBFIIIIF"}, // CTaskComplexFleeShooting::CTaskComplexFleeShooting(CEntity*, bool, float, int, int, int, int, float)
    {"_ZN32CTaskComplexFollowLeaderAnyMeansC1EP9CPedGroupP4CPedRK7CVector", "GER"}, // CTaskComplexFollowLeaderAnyMeans::CTaskComplexFollowLeaderAnyMeans(CPedGroup*, CPed*, CVector const&)
    {"_ZN32CTaskComplexFollowLeaderAnyMeansC2EP9CPedGroupP4CPedRK7CVector", "GER"}, // CTaskComplexFollowLeaderAnyMeans::CTaskComplexFollowLeaderAnyMeans(CPedGroup*, CPed*, CVector const&)
    {"_ZN35CTaskComplexFollowLeaderInFormationC1EP9CPedGroupP4CPedRK7CVectorf", "GERF"}, // CTaskComplexFollowLeaderInFormation::CTaskComplexFollowLeaderInFormation(CPedGroup*, CPed*, CVector const&, float)
    {"_ZN35CTaskComplexFollowLeaderInFormationC2EP9CPedGroupP4CPedRK7CVectorf", "GERF"}, // CTaskComplexFollowLeaderInFormation::CTaskComplexFollowLeaderInFormation(CPedGroup*, CPed*, CVector const&, float)
    {"_ZN35CTaskComplexFollowLeaderInFormationC1EP9CPedGroupP4CPediif", "GEIIF"}, // CTaskComplexFollowLeaderInFormation::CTaskComplexFollowLeaderInFormation(CPedGroup*, CPed*, int, int, float)
    {"_ZN35CTaskComplexFollowLeaderInFormationC2EP9CPedGroupP4CPediif", "GEIIF"}, // CTaskComplexFollowLeaderInFormation::CTaskComplexFollowLeaderInFormation(CPedGroup*, CPed*, int, int, float)
    {"_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib", "IRFFFBIB"}, // CTaskComplexFollowNodeRoute::CTaskComplexFollowNodeRoute(int, CVector const&, float, float, float, bool, int, bool)
    {"_ZN27CTaskComplexFollowNodeRouteC2EiRK7CVectorfffbib", "IRFFFBIB"}, // CTaskComplexFollowNodeRoute::CTaskComplexFollowNodeRoute(int, CVector const&, float, float, float, bool, int, bool)
    {"_ZN29CTaskComplexFollowPatrolRouteC1EiRK12CPatrolRouteiff", "ITIFF"}, // CTaskComplexFollowPatrolRoute::CTaskComplexFollowPatrolRoute(int, CPatrolRoute const&, int, float, float)
    {"_ZN29CTaskComplexFollowPatrolRouteC2EiRK12CPatrolRouteiff", "ITIFF"}, // CTaskComplexFollowPatrolRoute::CTaskComplexFollowPatrolRoute(int, CPatrolRoute const&, int, float, float)
    {"_ZN30CTaskComplexFollowPedFootstepsC1EP4CPed", "E"}, // CTaskComplexFollowPedFootsteps::CTaskComplexFollowPedFootsteps(CPed*)
    {"_ZN30CTaskComplexFollowPedFootstepsC2EP4CPed", "E"}, // CTaskComplexFollowPedFootsteps::CTaskComplexFollowPedFootsteps(CPed*)
    {"_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb", "IPIFFBBB"}, // CTaskComplexFollowPointRoute::CTaskComplexFollowPointRoute(int, CPointRoute const&, int, float, float, bool, bool, bool)
    {"_ZN28CTaskComplexFollowPointRouteC2EiRK11CPointRouteiffbbb", "IPIFFBBB"}, // CTaskComplexFollowPointRoute::CTaskComplexFollowPointRoute(int, CPointRoute const&, int, float, float, bool, bool, bool)
    {"_ZN25CTaskComplexGetOnBoatSeatC1EP8CVehicle", "E"}, // CTaskComplexGetOnBoatSeat::CTaskComplexGetOnBoatSeat(CVehicle*)
    {"_ZN25CTaskComplexGetOnBoatSeatC2EP8CVehicle", "E"}, // CTaskComplexGetOnBoatSeat::CTaskComplexGetOnBoatSeat(CVehicle*)
    {"_ZN26CTaskComplexGoPickUpEntityC1EP7CEntity12AssocGroupId", "EI"}, // CTaskComplexGoPickUpEntity::CTaskComplexGoPickUpEntity(CEntity*, AssocGroupId)
    {"_ZN26CTaskComplexGoPickUpEntityC2EP7CEntity12AssocGroupId", "EI"}, // CTaskComplexGoPickUpEntity::CTaskComplexGoPickUpEntity(CEntity*, AssocGroupId)
    {"_ZN33CTaskComplexGoToBoatSteeringWheelC1EP8CVehicle", "E"}, // CTaskComplexGoToBoatSteeringWheel::CTaskComplexGoToBoatSteeringWheel(CVehicle*)
    {"_ZN33CTaskComplexGoToBoatSteeringWheelC2EP8CVehicle", "E"}, // CTaskComplexGoToBoatSteeringWheel::CTaskComplexGoToBoatSteeringWheel(CVehicle*)
    {"_ZN36CTaskComplexGoToCarDoorAndStandStillC1EP8CVehicleibifffi", "EIBIFFFI"}, // CTaskComplexGoToCarDoorAndStandStill::CTaskComplexGoToCarDoorAndStandStill(CVehicle*, int, bool, int, float, float, float, int)
    {"_ZN36CTaskComplexGoToCarDoorAndStandStillC2EP8CVehicleibifffi", "EIBIFFFI"}, // CTaskComplexGoToCarDoorAndStandStill::CTaskComplexGoToCarDoorAndStandStill(CVehicle*, int, bool, int, float, float, float, int)
    {"_ZN27CTaskComplexGoToPointAimingC1EiRK7CVectorP7CEntityS0_ff", "IREVFF"}, // CTaskComplexGoToPointAiming::CTaskComplexGoToPointAiming(int, CVector const&, CEntity*, CVector, float, float)
    {"_ZN27CTaskComplexGoToPointAimingC2EiRK7CVectorP7CEntityS0_ff", "IREVFF"}, // CTaskComplexGoToPointAiming::CTaskComplexGoToPointAiming(int, CVector const&, CEntity*, CVector, float, float)
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingC1EiRK7CVectorffff", "IRFFFF"}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CTaskComplexGoToPointAndStandStillAndAchieveHeading(int, CVector const&, float, float, float, float)
    {"_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingC2EiRK7CVectorffff", "IRFFFF"}, // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CTaskComplexGoToPointAndStandStillAndAchieveHeading(int, CVector const&, float, float, float, float)
    {"_ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorP8CVehiclefi", "IREFI"}, // CTaskComplexGoToPointAnyMeans::CTaskComplexGoToPointAnyMeans(int, CVector const&, CVehicle*, float, int)
    {"_ZN29CTaskComplexGoToPointAnyMeansC2EiRK7CVectorP8CVehiclefi", "IREFI"}, // CTaskComplexGoToPointAnyMeans::CTaskComplexGoToPointAnyMeans(int, CVector const&, CVehicle*, float, int)
    {"_ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorfi", "IRFI"}, // CTaskComplexGoToPointAnyMeans::CTaskComplexGoToPointAnyMeans(int, CVector const&, float, int)
    {"_ZN29CTaskComplexGoToPointAnyMeansC2EiRK7CVectorfi", "IRFI"}, // CTaskComplexGoToPointAnyMeans::CTaskComplexGoToPointAnyMeans(int, CVector const&, float, int)
    {"_ZN27CTaskComplexGotoDoorAndOpenC1EP7CObject", "E"}, // CTaskComplexGotoDoorAndOpen::CTaskComplexGotoDoorAndOpen(CObject*)
    {"_ZN27CTaskComplexGotoDoorAndOpenC2EP7CObject", "E"}, // CTaskComplexGotoDoorAndOpen::CTaskComplexGotoDoorAndOpen(CObject*)
    {"_ZN27CTaskComplexGotoDoorAndOpenC1ERK7CVectorS2_", "RR"}, // CTaskComplexGotoDoorAndOpen::CTaskComplexGotoDoorAndOpen(CVector const&, CVector const&)
    {"_ZN27CTaskComplexGotoDoorAndOpenC2ERK7CVectorS2_", "RR"}, // CTaskComplexGotoDoorAndOpen::CTaskComplexGotoDoorAndOpen(CVector const&, CVector const&)
    {"_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed", "E"}, // CTaskComplexInvestigateDeadPed::CTaskComplexInvestigateDeadPed(CPed*)
    {"_ZN30CTaskComplexInvestigateDeadPedC2EP4CPed", "E"}, // CTaskComplexInvestigateDeadPed::CTaskComplexInvestigateDeadPed(CPed*)
    {"_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity", "RE"}, // CTaskComplexInvestigateDisturbance::CTaskComplexInvestigateDisturbance(CVector const&, CEntity*)
    {"_ZN34CTaskComplexInvestigateDisturbanceC2ERK7CVectorP7CEntity", "RE"}, // CTaskComplexInvestigateDisturbance::CTaskComplexInvestigateDisturbance(CVector const&, CEntity*)
    {"_ZN24CTaskComplexKillCriminalC1EP4CPedb", "EB"}, // CTaskComplexKillCriminal::CTaskComplexKillCriminal(CPed*, bool)
    {"_ZN24CTaskComplexKillCriminalC2EP4CPedb", "EB"}, // CTaskComplexKillCriminal::CTaskComplexKillCriminal(CPed*, bool)
    {"_ZN27CTaskComplexKillPedFromBoatC1EP4CPed", "E"}, // CTaskComplexKillPedFromBoat::CTaskComplexKillPedFromBoat(CPed*)
    {"_ZN27CTaskComplexKillPedFromBoatC2EP4CPed", "E"}, // CTaskComplexKillPedFromBoat::CTaskComplexKillPedFromBoat(CPed*)
    {"_ZN30CTaskComplexKillPedGroupOnFootC1EiP4CPed", "IE"}, // CTaskComplexKillPedGroupOnFoot::CTaskComplexKillPedGroupOnFoot(int, CPed*)
    {"_ZN30CTaskComplexKillPedGroupOnFootC2EiP4CPed", "IE"}, // CTaskComplexKillPedGroupOnFoot::CTaskComplexKillPedGroupOnFoot(int, CPed*)
    {"_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji", "EIIIII"}, // CTaskComplexKillPedOnFoot::CTaskComplexKillPedOnFoot(CPed*, int, unsigned int, unsigned int, unsigned int, int)
    {"_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji", "EIIIII"}, // CTaskComplexKillPedOnFoot::CTaskComplexKillPedOnFoot(CPed*, int, unsigned int, unsigned int, unsigned int, int)
    {"_ZN30CTaskComplexKillPedOnFootMeleeC1EP4CPed", "E"}, // CTaskComplexKillPedOnFootMelee::CTaskComplexKillPedOnFootMelee(CPed*)
    {"_ZN30CTaskComplexKillPedOnFootMeleeC2EP4CPed", "E"}, // CTaskComplexKillPedOnFootMelee::CTaskComplexKillPedOnFootMelee(CPed*)
    {"_ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed", "E"}, // CTaskComplexKillPedOnFootStealth::CTaskComplexKillPedOnFootStealth(CPed*)
    {"_ZN32CTaskComplexKillPedOnFootStealthC2EP4CPed", "E"}, // CTaskComplexKillPedOnFootStealth::CTaskComplexKillPedOnFootStealth(CPed*)
    {"_ZN21CTaskComplexLeaveBoatC1EP8CVehiclei", "EI"}, // CTaskComplexLeaveBoat::CTaskComplexLeaveBoat(CVehicle*, int)
    {"_ZN21CTaskComplexLeaveBoatC2EP8CVehiclei", "EI"}, // CTaskComplexLeaveBoat::CTaskComplexLeaveBoat(CVehicle*, int)
    {"_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb", "EIIBB"}, // CTaskComplexLeaveCar::CTaskComplexLeaveCar(CVehicle*, int, int, bool, bool)
    {"_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb", "EIIBB"}, // CTaskComplexLeaveCar::CTaskComplexLeaveCar(CVehicle*, int, int, bool, bool)
    {"_ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib", "ERIIB"}, // CTaskComplexLeaveCarAndFlee::CTaskComplexLeaveCarAndFlee(CVehicle*, CVector const&, int, int, bool)
    {"_ZN27CTaskComplexLeaveCarAndFleeC2EP8CVehicleRK7CVectoriib", "ERIIB"}, // CTaskComplexLeaveCarAndFlee::CTaskComplexLeaveCarAndFlee(CVehicle*, CVector const&, int, int, bool)
    {"_ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib", "EIIB"}, // CTaskComplexLeaveCarAndWander::CTaskComplexLeaveCarAndWander(CVehicle*, int, int, bool)
    {"_ZN29CTaskComplexLeaveCarAndWanderC2EP8CVehicleiib", "EIIB"}, // CTaskComplexLeaveCarAndWander::CTaskComplexLeaveCarAndWander(CVehicle*, int, int, bool)
    {"_ZN35CTaskComplexLeaveCarAsPassengerWaitC1EP8CVehicle", "E"}, // CTaskComplexLeaveCarAsPassengerWait::CTaskComplexLeaveCarAsPassengerWait(CVehicle*)
    {"_ZN35CTaskComplexLeaveCarAsPassengerWaitC2EP8CVehicle", "E"}, // CTaskComplexLeaveCarAsPassengerWait::CTaskComplexLeaveCarAsPassengerWait(CVehicle*)
    {"_ZN32CTaskComplexMedicTreatInjuredPedC1EP8CVehicleP4CPedb", "EEB"}, // CTaskComplexMedicTreatInjuredPed::CTaskComplexMedicTreatInjuredPed(CVehicle*, CPed*, bool)
    {"_ZN32CTaskComplexMedicTreatInjuredPedC2EP8CVehicleP4CPedb", "EEB"}, // CTaskComplexMedicTreatInjuredPed::CTaskComplexMedicTreatInjuredPed(CVehicle*, CPed*, bool)
    {"_ZN19CTaskComplexPartnerC2EPcP4CPedhfhi7CVector", "SEBFBIV"}, // CTaskComplexPartner::CTaskComplexPartner(char*, CPed*, unsigned char, float, unsigned char, int, CVector)
    {"_ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector", "SEBFIBBV"}, // CTaskComplexPartnerChat::CTaskComplexPartnerChat(char*, CPed*, unsigned char, float, int, unsigned char, unsigned char, CVector)
    {"_ZN23CTaskComplexPartnerChatC2EPcP4CPedhfihh7CVector", "SEBFIBBV"}, // CTaskComplexPartnerChat::CTaskComplexPartnerChat(char*, CPed*, unsigned char, float, int, unsigned char, unsigned char, CVector)
    {"_ZN22CTaskComplexPassObjectC1EP4CPedh", "EB"}, // CTaskComplexPassObject::CTaskComplexPassObject(CPed*, unsigned char)
    {"_ZN22CTaskComplexPassObjectC2EP4CPedh", "EB"}, // CTaskComplexPassObject::CTaskComplexPassObject(CPed*, unsigned char)
    {"_ZN29CTaskComplexProstituteSolicitC1EP4CPed", "E"}, // CTaskComplexProstituteSolicit::CTaskComplexProstituteSolicit(CPed*)
    {"_ZN29CTaskComplexProstituteSolicitC2EP4CPed", "E"}, // CTaskComplexProstituteSolicit::CTaskComplexProstituteSolicit(CPed*)
    {"_ZN25CTaskComplexReactToAttackC1E11eWeaponTypeP7CEntityfi14ePedPieceTypes", "IEFII"}, // CTaskComplexReactToAttack::CTaskComplexReactToAttack(eWeaponType, CEntity*, float, int, ePedPieceTypes)
    {"_ZN25CTaskComplexReactToAttackC2E11eWeaponTypeP7CEntityfi14ePedPieceTypes", "IEFII"}, // CTaskComplexReactToAttack::CTaskComplexReactToAttack(eWeaponType, CEntity*, float, int, ePedPieceTypes)
    {"_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed", "E"}, // CTaskComplexReactToGunAimedAt::CTaskComplexReactToGunAimedAt(CPed*)
    {"_ZN29CTaskComplexReactToGunAimedAtC2EP4CPed", "E"}, // CTaskComplexReactToGunAimedAt::CTaskComplexReactToGunAimedAt(CPed*)
    {"_ZN20CTaskComplexRoadRageC1EP4CPed", "E"}, // CTaskComplexRoadRage::CTaskComplexRoadRage(CPed*)
    {"_ZN20CTaskComplexRoadRageC2EP4CPed", "E"}, // CTaskComplexRoadRage::CTaskComplexRoadRage(CPed*)
    {"_ZN32CTaskComplexScreamInCarThenLeaveC1EP8CVehiclei", "EI"}, // CTaskComplexScreamInCarThenLeave::CTaskComplexScreamInCarThenLeave(CVehicle*, int)
    {"_ZN32CTaskComplexScreamInCarThenLeaveC2EP8CVehiclei", "EI"}, // CTaskComplexScreamInCarThenLeave::CTaskComplexScreamInCarThenLeave(CVehicle*, int)
    {"_ZN36CTaskComplexSeekCoverUntilTargetDeadC1EP4CPed", "E"}, // CTaskComplexSeekCoverUntilTargetDead::CTaskComplexSeekCoverUntilTargetDead(CPed*)
    {"_ZN36CTaskComplexSeekCoverUntilTargetDeadC2EP4CPed", "E"}, // CTaskComplexSeekCoverUntilTargetDead::CTaskComplexSeekCoverUntilTargetDead(CPed*)
    {"_ZN36CTaskComplexSeekCoverUntilTargetDeadC1Ei", "I"}, // CTaskComplexSeekCoverUntilTargetDead::CTaskComplexSeekCoverUntilTargetDead(int)
    {"_ZN36CTaskComplexSeekCoverUntilTargetDeadC2Ei", "I"}, // CTaskComplexSeekCoverUntilTargetDead::CTaskComplexSeekCoverUntilTargetDead(int)
    {"_ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff", "EFF"}, // CTaskComplexSeekEntityAiming::CTaskComplexSeekEntityAiming(CEntity*, float, float)
    {"_ZN28CTaskComplexSeekEntityAimingC2EP7CEntityff", "EFF"}, // CTaskComplexSeekEntityAiming::CTaskComplexSeekEntityAiming(CEntity*, float, float)
    {"_ZN24CTaskComplexShuffleSeatsC1EP8CVehicle", "E"}, // CTaskComplexShuffleSeats::CTaskComplexShuffleSeats(CVehicle*)
    {"_ZN24CTaskComplexShuffleSeatsC2EP8CVehicle", "E"}, // CTaskComplexShuffleSeats::CTaskComplexShuffleSeats(CVehicle*)
    {"_ZN23CTaskComplexSignalAtPedC1EP4CPedih", "EIB"}, // CTaskComplexSignalAtPed::CTaskComplexSignalAtPed(CPed*, int, unsigned char)
    {"_ZN23CTaskComplexSignalAtPedC2EP4CPedih", "EIB"}, // CTaskComplexSignalAtPed::CTaskComplexSignalAtPed(CPed*, int, unsigned char)
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif", "EBFIIF"}, // CTaskComplexSmartFleeEntity::CTaskComplexSmartFleeEntity(CEntity*, bool, float, int, int, float)
    {"_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif", "EBFIIF"}, // CTaskComplexSmartFleeEntity::CTaskComplexSmartFleeEntity(CEntity*, bool, float, int, int, float)
    {"_ZN22CTaskComplexStareAtPedC1EP9CPedGroupP4CPedi", "GEI"}, // CTaskComplexStareAtPed::CTaskComplexStareAtPed(CPedGroup*, CPed*, int)
    {"_ZN22CTaskComplexStareAtPedC2EP9CPedGroupP4CPedi", "GEI"}, // CTaskComplexStareAtPed::CTaskComplexStareAtPed(CPedGroup*, CPed*, int)
    {"_ZN20CTaskComplexStealCarC1EP8CVehicle", "E"}, // CTaskComplexStealCar::CTaskComplexStealCar(CVehicle*)
    {"_ZN20CTaskComplexStealCarC2EP8CVehicle", "E"}, // CTaskComplexStealCar::CTaskComplexStealCar(CVehicle*)
    {"_ZN20CTaskComplexSunbatheC1EP7CObjectb", "EB"}, // CTaskComplexSunbathe::CTaskComplexSunbathe(CObject*, bool)
    {"_ZN20CTaskComplexSunbatheC2EP7CObjectb", "EB"}, // CTaskComplexSunbathe::CTaskComplexSunbathe(CObject*, bool)
    {"_ZN23CTaskComplexTrackEntityC1EP7CEntity7CVectorhiffh", "EVBIFFB"}, // CTaskComplexTrackEntity::CTaskComplexTrackEntity(CEntity*, CVector, unsigned char, int, float, float, unsigned char)
    {"_ZN23CTaskComplexTrackEntityC2EP7CEntity7CVectorhiffh", "EVBIFFB"}, // CTaskComplexTrackEntity::CTaskComplexTrackEntity(CEntity*, CVector, unsigned char, int, float, float, unsigned char)
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff", "EFF"}, // CTaskComplexTurnToFaceEntityOrCoord::CTaskComplexTurnToFaceEntityOrCoord(CEntity*, float, float)
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordC2EP7CEntityff", "EFF"}, // CTaskComplexTurnToFaceEntityOrCoord::CTaskComplexTurnToFaceEntityOrCoord(CEntity*, float, float)
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordC1ERK7CVectorff", "RFF"}, // CTaskComplexTurnToFaceEntityOrCoord::CTaskComplexTurnToFaceEntityOrCoord(CVector const&, float, float)
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordC2ERK7CVectorff", "RFF"}, // CTaskComplexTurnToFaceEntityOrCoord::CTaskComplexTurnToFaceEntityOrCoord(CVector const&, float, float)
    {"_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity", "XE"}, // CTaskComplexUseEffect::CTaskComplexUseEffect(C2dEffect*, CEntity*)
    {"_ZN21CTaskComplexUseEffectC2EP9C2dEffectP7CEntity", "XE"}, // CTaskComplexUseEffect::CTaskComplexUseEffect(C2dEffect*, CEntity*)
    {"_ZN32CTaskComplexUseScriptedAttractorC1EPK13CPedAttractor", "X"}, // CTaskComplexUseScriptedAttractor::CTaskComplexUseScriptedAttractor(CPedAttractor const*)
    {"_ZN32CTaskComplexUseScriptedAttractorC2EPK13CPedAttractor", "X"}, // CTaskComplexUseScriptedAttractor::CTaskComplexUseScriptedAttractor(CPedAttractor const*)
    {"_ZN23CTaskComplexUseSwatRopeC1EiP5CHeli", "IE"}, // CTaskComplexUseSwatRope::CTaskComplexUseSwatRope(int, CHeli*)
    {"_ZN23CTaskComplexUseSwatRopeC2EiP5CHeli", "IE"}, // CTaskComplexUseSwatRope::CTaskComplexUseSwatRope(int, CHeli*)
    {"_ZN25CTaskComplexWaitForBackupC1EP4CPedS1_f", "EEF"}, // CTaskComplexWaitForBackup::CTaskComplexWaitForBackup(CPed*, CPed*, float)
    {"_ZN25CTaskComplexWaitForBackupC2EP4CPedS1_f", "EEF"}, // CTaskComplexWaitForBackup::CTaskComplexWaitForBackup(CPed*, CPed*, float)
    {"_ZN22CTaskComplexWaitForPedC1EP4CPedfih", "EFIB"}, // CTaskComplexWaitForPed::CTaskComplexWaitForPed(CPed*, float, int, unsigned char)
    {"_ZN22CTaskComplexWaitForPedC2EP4CPedfih", "EFIB"}, // CTaskComplexWaitForPed::CTaskComplexWaitForPed(CPed*, float, int, unsigned char)
    {"_ZN28CTaskComplexWalkAlongsidePedC1EP4CPedf", "EF"}, // CTaskComplexWalkAlongsidePed::CTaskComplexWalkAlongsidePed(CPed*, float)
    {"_ZN28CTaskComplexWalkAlongsidePedC2EP4CPedf", "EF"}, // CTaskComplexWalkAlongsidePed::CTaskComplexWalkAlongsidePed(CPed*, float)
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiP7CEntityRK7CVectorS4_S4_b", "IERRRB"}, // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CEntity*, CVector const&, CVector const&, CVector const&, bool)
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptC2EiP7CEntityRK7CVectorS4_S4_b", "IERRRB"}, // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CEntity*, CVector const&, CVector const&, CVector const&, bool)
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiRK7CVectorS2_S2_b", "IRRRB"}, // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CVector const&, CVector const&, CVector const&, bool)
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptC2EiRK7CVectorS2_S2_b", "IRRRB"}, // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CVector const&, CVector const&, CVector const&, bool)
    {"_ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi", "IREBI"}, // CTaskComplexWalkRoundCar::CTaskComplexWalkRoundCar(int, CVector const&, CVehicle const*, bool, int)
    {"_ZN24CTaskComplexWalkRoundCarC2EiRK7CVectorPK8CVehiclebi", "IREBI"}, // CTaskComplexWalkRoundCar::CTaskComplexWalkRoundCar(int, CVector const&, CVehicle const*, bool, int)
    {"_ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity", "IRE"}, // CTaskComplexWalkRoundObject::CTaskComplexWalkRoundObject(int, CVector const&, CEntity*)
    {"_ZN27CTaskComplexWalkRoundObjectC2EiRK7CVectorP7CEntity", "IRE"}, // CTaskComplexWalkRoundObject::CTaskComplexWalkRoundObject(int, CVector const&, CEntity*)
    {"_ZN18CTaskGangHasslePedC1EP4CPediii", "EIII"}, // CTaskGangHasslePed::CTaskGangHasslePed(CPed*, int, int, int)
    {"_ZN18CTaskGangHasslePedC2EP4CPediii", "EIII"}, // CTaskGangHasslePed::CTaskGangHasslePed(CPed*, int, int, int)
    {"_ZN22CTaskGangHassleVehicleC1EP8CVehicleihff", "EIBFF"}, // CTaskGangHassleVehicle::CTaskGangHassleVehicle(CVehicle*, int, unsigned char, float, float)
    {"_ZN22CTaskGangHassleVehicleC2EP8CVehicleihff", "EIBFF"}, // CTaskGangHassleVehicle::CTaskGangHassleVehicle(CVehicle*, int, unsigned char, float, float)
    {"_ZN23CTaskGoToVehicleAndLeanC1EP8CVehiclei", "EI"}, // CTaskGoToVehicleAndLean::CTaskGoToVehicleAndLean(CVehicle*, int)
    {"_ZN23CTaskGoToVehicleAndLeanC2EP8CVehiclei", "EI"}, // CTaskGoToVehicleAndLean::CTaskGoToVehicleAndLean(CVehicle*, int)
    {"_ZN21CTaskInteriorBeInShopC1EP15InteriorGroup_c", "X"}, // CTaskInteriorBeInShop::CTaskInteriorBeInShop(InteriorGroup_c*)
    {"_ZN21CTaskInteriorBeInShopC2EP15InteriorGroup_c", "X"}, // CTaskInteriorBeInShop::CTaskInteriorBeInShop(InteriorGroup_c*)
    {"_ZN18CTaskLeanOnVehicleC1EP7CEntityih", "EIB"}, // CTaskLeanOnVehicle::CTaskLeanOnVehicle(CEntity*, int, unsigned char)
    {"_ZN18CTaskLeanOnVehicleC2EP7CEntityih", "EIB"}, // CTaskLeanOnVehicle::CTaskLeanOnVehicle(CEntity*, int, unsigned char)
    {"_ZN35CTaskSimpleAffectSecondaryBehaviourC1EbiP5CTask", "BIX"}, // CTaskSimpleAffectSecondaryBehaviour::CTaskSimpleAffectSecondaryBehaviour(bool, int, CTask*)
    {"_ZN35CTaskSimpleAffectSecondaryBehaviourC2EbiP5CTask", "BIX"}, // CTaskSimpleAffectSecondaryBehaviour::CTaskSimpleAffectSecondaryBehaviour(bool, int, CTask*)
    {"_ZN20CTaskSimpleArrestPedC1EP4CPed", "E"}, // CTaskSimpleArrestPed::CTaskSimpleArrestPed(CPed*)
    {"_ZN20CTaskSimpleArrestPedC2EP4CPed", "E"}, // CTaskSimpleArrestPed::CTaskSimpleArrestPed(CPed*)
    {"_ZN16CTaskSimpleBeHitC1EP4CPed14ePedPieceTypesii", "EIII"}, // CTaskSimpleBeHit::CTaskSimpleBeHit(CPed*, ePedPieceTypes, int, int)
    {"_ZN16CTaskSimpleBeHitC2EP4CPed14ePedPieceTypesii", "EIII"}, // CTaskSimpleBeHit::CTaskSimpleBeHit(CPed*, ePedPieceTypes, int, int)
    {"_ZN21CTaskSimpleBikeJackedC1EP8CVehicleiiP4CPedb", "EIIEB"}, // CTaskSimpleBikeJacked::CTaskSimpleBikeJacked(CVehicle*, int, int, CPed*, bool)
    {"_ZN21CTaskSimpleBikeJackedC2EP8CVehicleiiP4CPedb", "EIIEB"}, // CTaskSimpleBikeJacked::CTaskSimpleBikeJacked(CVehicle*, int, int, CPed*, bool)
    {"_ZN19CTaskSimpleCarAlignC1EP8CVehicleRK7CVectoriP28CTaskUtilityLineUpPedWithCar", "ERIU"}, // CTaskSimpleCarAlign::CTaskSimpleCarAlign(CVehicle*, CVector const&, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN19CTaskSimpleCarAlignC2EP8CVehicleRK7CVectoriP28CTaskUtilityLineUpPedWithCar", "ERIU"}, // CTaskSimpleCarAlign::CTaskSimpleCarAlign(CVehicle*, CVector const&, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN33CTaskSimpleCarCloseDoorFromInsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarCloseDoorFromInside::CTaskSimpleCarCloseDoorFromInside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN33CTaskSimpleCarCloseDoorFromInsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarCloseDoorFromInside::CTaskSimpleCarCloseDoorFromInside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarCloseDoorFromOutside::CTaskSimpleCarCloseDoorFromOutside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN34CTaskSimpleCarCloseDoorFromOutsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarCloseDoorFromOutside::CTaskSimpleCarCloseDoorFromOutside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb", "EUB"}, // CTaskSimpleCarDrive::CTaskSimpleCarDrive(CVehicle*, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtilityLineUpPedWithCarb", "EUB"}, // CTaskSimpleCarDrive::CTaskSimpleCarDrive(CVehicle*, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN21CTaskSimpleCarFallOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarFallOut::CTaskSimpleCarFallOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN21CTaskSimpleCarFallOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarFallOut::CTaskSimpleCarFallOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN25CTaskSimpleCarForcePedOutC1EP8CVehiclei", "EI"}, // CTaskSimpleCarForcePedOut::CTaskSimpleCarForcePedOut(CVehicle*, int)
    {"_ZN25CTaskSimpleCarForcePedOutC2EP8CVehiclei", "EI"}, // CTaskSimpleCarForcePedOut::CTaskSimpleCarForcePedOut(CVehicle*, int)
    {"_ZN19CTaskSimpleCarGetInC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarGetIn::CTaskSimpleCarGetIn(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN19CTaskSimpleCarGetInC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarGetIn::CTaskSimpleCarGetIn(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN20CTaskSimpleCarGetOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarGetOut::CTaskSimpleCarGetOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN20CTaskSimpleCarGetOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarGetOut::CTaskSimpleCarGetOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN21CTaskSimpleCarJumpOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarJumpOut::CTaskSimpleCarJumpOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN21CTaskSimpleCarJumpOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarJumpOut::CTaskSimpleCarJumpOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN33CTaskSimpleCarOpenDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb", "EIUB"}, // CTaskSimpleCarOpenDoorFromOutside::CTaskSimpleCarOpenDoorFromOutside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN33CTaskSimpleCarOpenDoorFromOutsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb", "EIUB"}, // CTaskSimpleCarOpenDoorFromOutside::CTaskSimpleCarOpenDoorFromOutside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarOpenLockedDoorFromOutside::CTaskSimpleCarOpenLockedDoorFromOutside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarOpenLockedDoorFromOutside::CTaskSimpleCarOpenLockedDoorFromOutside(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar", "EU"}, // CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle*, CTaskUtilityLineUpPedWithCar*)
    {"_ZN30CTaskSimpleCarSetPedInAsDriverC2EP8CVehicleP28CTaskUtilityLineUpPedWithCar", "EU"}, // CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle*, CTaskUtilityLineUpPedWithCar*)
    {"_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarSetPedInAsPassenger::CTaskSimpleCarSetPedInAsPassenger(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN33CTaskSimpleCarSetPedInAsPassengerC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarSetPedInAsPassenger::CTaskSimpleCarSetPedInAsPassenger(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib", "EIB"}, // CTaskSimpleCarSetPedOut::CTaskSimpleCarSetPedOut(CVehicle*, int, bool)
    {"_ZN23CTaskSimpleCarSetPedOutC2EP8CVehicleib", "EIB"}, // CTaskSimpleCarSetPedOut::CTaskSimpleCarSetPedOut(CVehicle*, int, bool)
    {"_ZN34CTaskSimpleCarSetPedSlowDraggedOutC1EP8CVehiclei", "EI"}, // CTaskSimpleCarSetPedSlowDraggedOut::CTaskSimpleCarSetPedSlowDraggedOut(CVehicle*, int)
    {"_ZN34CTaskSimpleCarSetPedSlowDraggedOutC2EP8CVehiclei", "EI"}, // CTaskSimpleCarSetPedSlowDraggedOut::CTaskSimpleCarSetPedSlowDraggedOut(CVehicle*, int)
    {"_ZN21CTaskSimpleCarShuffleC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarShuffle::CTaskSimpleCarShuffle(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN21CTaskSimpleCarShuffleC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimpleCarShuffle::CTaskSimpleCarShuffle(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN30CTaskSimpleCarSlowBeDraggedOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb", "EIUB"}, // CTaskSimpleCarSlowBeDraggedOut::CTaskSimpleCarSlowBeDraggedOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN30CTaskSimpleCarSlowBeDraggedOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb", "EIUB"}, // CTaskSimpleCarSlowBeDraggedOut::CTaskSimpleCarSlowBeDraggedOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN28CTaskSimpleCarSlowDragPedOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb", "EIUB"}, // CTaskSimpleCarSlowDragPedOut::CTaskSimpleCarSlowDragPedOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN28CTaskSimpleCarSlowDragPedOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb", "EIUB"}, // CTaskSimpleCarSlowDragPedOut::CTaskSimpleCarSlowDragPedOut(CVehicle*, int, CTaskUtilityLineUpPedWithCar*, bool)
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC1EP8CVehicleii", "EII"}, // CTaskSimpleCarWaitForDoorNotToBeInUse::CTaskSimpleCarWaitForDoorNotToBeInUse(CVehicle*, int, int)
    {"_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC2EP8CVehicleii", "EII"}, // CTaskSimpleCarWaitForDoorNotToBeInUse::CTaskSimpleCarWaitForDoorNotToBeInUse(CVehicle*, int, int)
    {"_ZN28CTaskSimpleCarWaitToSlowDownC1EP8CVehiclei", "EI"}, // CTaskSimpleCarWaitToSlowDown::CTaskSimpleCarWaitToSlowDown(CVehicle*, int)
    {"_ZN28CTaskSimpleCarWaitToSlowDownC2EP8CVehiclei", "EI"}, // CTaskSimpleCarWaitToSlowDown::CTaskSimpleCarWaitToSlowDown(CVehicle*, int)
    {"_ZN18CTaskSimpleChokingC1EP4CPedh", "EB"}, // CTaskSimpleChoking::CTaskSimpleChoking(CPed*, unsigned char)
    {"_ZN18CTaskSimpleChokingC2EP4CPedh", "EB"}, // CTaskSimpleChoking::CTaskSimpleChoking(CPed*, unsigned char)
    {"_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab", "ERFBBB"}, // CTaskSimpleClimb::CTaskSimpleClimb(CEntity*, CVector const&, float, unsigned char, signed char, bool)
    {"_ZN16CTaskSimpleClimbC2EP7CEntityRK7CVectorfhab", "ERFBBB"}, // CTaskSimpleClimb::CTaskSimpleClimb(CEntity*, CVector const&, float, unsigned char, signed char, bool)
    {"_ZN14CTaskSimpleDieC1E12AssocGroupId11AnimationIdff", "IIFF"}, // CTaskSimpleDie::CTaskSimpleDie(AssocGroupId, AnimationId, float, float)
    {"_ZN14CTaskSimpleDieC2E12AssocGroupId11AnimationIdff", "IIFF"}, // CTaskSimpleDie::CTaskSimpleDie(AssocGroupId, AnimationId, float, float)
    {"_ZN14CTaskSimpleDieC1EP19CAnimBlendHierarchyiff", "XIFF"}, // CTaskSimpleDie::CTaskSimpleDie(CAnimBlendHierarchy*, int, float, float)
    {"_ZN14CTaskSimpleDieC2EP19CAnimBlendHierarchyiff", "XIFF"}, // CTaskSimpleDie::CTaskSimpleDie(CAnimBlendHierarchy*, int, float, float)
    {"_ZN14CTaskSimpleDieC1EPKcS1_iff", "SSIFF"}, // CTaskSimpleDie::CTaskSimpleDie(char const*, char const*, int, float, float)
    {"_ZN14CTaskSimpleDieC2EPKcS1_iff", "SSIFF"}, // CTaskSimpleDie::CTaskSimpleDie(char const*, char const*, int, float, float)
    {"_ZN33CTaskSimpleDuckWhileShotsWhizzingC1Et", "I"}, // CTaskSimpleDuckWhileShotsWhizzing::CTaskSimpleDuckWhileShotsWhizzing(unsigned short)
    {"_ZN33CTaskSimpleDuckWhileShotsWhizzingC2Et", "I"}, // CTaskSimpleDuckWhileShotsWhizzing::CTaskSimpleDuckWhileShotsWhizzing(unsigned short)
    {"_ZN22CTaskSimpleEvasiveDiveC1EP8CVehicle", "E"}, // CTaskSimpleEvasiveDive::CTaskSimpleEvasiveDive(CVehicle*)
    {"_ZN22CTaskSimpleEvasiveDiveC2EP8CVehicle", "E"}, // CTaskSimpleEvasiveDive::CTaskSimpleEvasiveDive(CVehicle*)
    {"_ZN22CTaskSimpleEvasiveStepC1EP7CEntity", "E"}, // CTaskSimpleEvasiveStep::CTaskSimpleEvasiveStep(CEntity*)
    {"_ZN22CTaskSimpleEvasiveStepC2EP7CEntity", "E"}, // CTaskSimpleEvasiveStep::CTaskSimpleEvasiveStep(CEntity*)
    {"_ZN26CTaskSimpleFightingControlC1EP7CEntityff", "EFF"}, // CTaskSimpleFightingControl::CTaskSimpleFightingControl(CEntity*, float, float)
    {"_ZN26CTaskSimpleFightingControlC2EP7CEntityff", "EFF"}, // CTaskSimpleFightingControl::CTaskSimpleFightingControl(CEntity*, float, float)
    {"_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab", "ErFBBB"}, // CTaskSimpleGangDriveBy::CTaskSimpleGangDriveBy(CEntity*, CVector const*, float, signed char, signed char, bool)
    {"_ZN22CTaskSimpleGangDriveByC2EP7CEntityPK7CVectorfaab", "ErFBBB"}, // CTaskSimpleGangDriveBy::CTaskSimpleGangDriveBy(CEntity*, CVector const*, float, signed char, signed char, bool)
    {"_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi", "ErrBII"}, // CTaskSimpleGunControl::CTaskSimpleGunControl(CEntity*, CVector const*, CVector const*, signed char, short, int)
    {"_ZN21CTaskSimpleGunControlC2EP7CEntityPK7CVectorS4_asi", "ErrBII"}, // CTaskSimpleGunControl::CTaskSimpleGunControl(CEntity*, CVector const*, CVector const*, signed char, short, int)
    {"_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb", "ErBBIIB"}, // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, AnimationId, AssocGroupId, bool)
    {"_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb", "ErBBIIB"}, // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, AnimationId, AssocGroupId, bool)
    {"_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyi", "ErBBXXI"}, // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, CAnimBlock*, CAnimBlendHierarchy*, int)
    {"_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyi", "ErBBXXI"}, // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, CAnimBlock*, CAnimBlendHierarchy*, int)
    {"_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhhPKcS6_i", "ErBBSSI"}, // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, char const*, char const*, int)
    {"_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhhPKcS6_i", "ErBBSSI"}, // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, char const*, char const*, int)
    {"_ZN18CTaskSimpleIKChainC1EPci5RwV3diP7CEntityiS1_fii", "SIVIEIVFII"}, // CTaskSimpleIKChain::CTaskSimpleIKChain(char*, int, RwV3d, int, CEntity*, int, RwV3d, float, int, int)
    {"_ZN18CTaskSimpleIKChainC2EPci5RwV3diP7CEntityiS1_fii", "SIVIEIVFII"}, // CTaskSimpleIKChain::CTaskSimpleIKChain(char*, int, RwV3d, int, CEntity*, int, RwV3d, float, int, int)
    {"_ZN19CTaskSimpleIKLookAtC1EPcP7CEntityii5RwV3dhfii", "SEIIVBFII"}, // CTaskSimpleIKLookAt::CTaskSimpleIKLookAt(char*, CEntity*, int, int, RwV3d, unsigned char, float, int, int)
    {"_ZN19CTaskSimpleIKLookAtC2EPcP7CEntityii5RwV3dhfii", "SEIIVBFII"}, // CTaskSimpleIKLookAt::CTaskSimpleIKLookAt(char*, CEntity*, int, int, RwV3d, unsigned char, float, int, int)
    {"_ZN21CTaskSimpleIKPointArmC1EPciP7CEntityi5RwV3dfi", "SIEIVFI"}, // CTaskSimpleIKPointArm::CTaskSimpleIKPointArm(char*, int, CEntity*, int, RwV3d, float, int)
    {"_ZN21CTaskSimpleIKPointArmC2EPciP7CEntityi5RwV3dfi", "SIEIVFI"}, // CTaskSimpleIKPointArm::CTaskSimpleIKPointArm(char*, int, CEntity*, int, RwV3d, float, int)
    {"_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity", "rFIE"}, // CTaskSimpleJetPack::CTaskSimpleJetPack(CVector const*, float, int, CEntity*)
    {"_ZN18CTaskSimpleJetPackC2EPK7CVectorfiP7CEntity", "rFIE"}, // CTaskSimpleJetPack::CTaskSimpleJetPack(CVector const*, float, int, CEntity*)
    {"_ZN21CTaskSimplePickUpBikeC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimplePickUpBike::CTaskSimplePickUpBike(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN21CTaskSimplePickUpBikeC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar", "EIU"}, // CTaskSimplePickUpBike::CTaskSimplePickUpBike(CVehicle*, int, CTaskUtilityLineUpPedWithCar*)
    {"_ZN23CTaskSimplePickUpEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf", "ErBBIIF"}, // CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(CEntity*, CVector const*, unsigned char, unsigned char, AnimationId, AssocGroupId, float)
    {"_ZN23CTaskSimplePickUpEntityC2EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf", "ErBBIIF"}, // CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(CEntity*, CVector const*, unsigned char, unsigned char, AnimationId, AssocGroupId, float)
    {"_ZN23CTaskSimplePickUpEntityC1EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif", "ErBBXXIF"}, // CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(CEntity*, CVector const*, unsigned char, unsigned char, CAnimBlock*, CAnimBlendHierarchy*, int, float)
    {"_ZN23CTaskSimplePickUpEntityC2EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif", "ErBBXXIF"}, // CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(CEntity*, CVector const*, unsigned char, unsigned char, CAnimBlock*, CAnimBlendHierarchy*, int, float)
    {"_ZN23CTaskSimplePickUpEntityC1EP7CEntityPK7CVectorhhPKcS6_if", "ErBBSSIF"}, // CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(CEntity*, CVector const*, unsigned char, unsigned char, char const*, char const*, int, float)
    {"_ZN23CTaskSimplePickUpEntityC2EP7CEntityPK7CVectorhhPKcS6_if", "ErBBSSIF"}, // CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(CEntity*, CVector const*, unsigned char, unsigned char, char const*, char const*, int, float)
    {"_ZN23CTaskSimplePlayerOnFootC1Ev", ""}, // CTaskSimplePlayerOnFoot::CTaskSimplePlayerOnFoot()
    {"_ZN23CTaskSimplePlayerOnFootC2Ev", ""}, // CTaskSimplePlayerOnFoot::CTaskSimplePlayerOnFoot()
    {"_ZN24CTaskSimplePutDownEntityC1Ev", ""}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity()
    {"_ZN24CTaskSimplePutDownEntityC2Ev", ""}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity()
    {"_ZN24CTaskSimplePutDownEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf", "ErBBIIF"}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(CEntity*, CVector const*, unsigned char, unsigned char, AnimationId, AssocGroupId, float)
    {"_ZN24CTaskSimplePutDownEntityC2EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf", "ErBBIIF"}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(CEntity*, CVector const*, unsigned char, unsigned char, AnimationId, AssocGroupId, float)
    {"_ZN24CTaskSimplePutDownEntityC1EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif", "ErBBXXIF"}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(CEntity*, CVector const*, unsigned char, unsigned char, CAnimBlock*, CAnimBlendHierarchy*, int, float)
    {"_ZN24CTaskSimplePutDownEntityC2EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif", "ErBBXXIF"}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(CEntity*, CVector const*, unsigned char, unsigned char, CAnimBlock*, CAnimBlendHierarchy*, int, float)
    {"_ZN24CTaskSimplePutDownEntityC1EP7CEntityPK7CVectorhhPKcS6_if", "ErBBSSIF"}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(CEntity*, CVector const*, unsigned char, unsigned char, char const*, char const*, int, float)
    {"_ZN24CTaskSimplePutDownEntityC2EP7CEntityPK7CVectorhhPKcS6_if", "ErBBSSIF"}, // CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(CEntity*, CVector const*, unsigned char, unsigned char, char const*, char const*, int, float)
    {"_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfiPKcb", "IIFISB"}, // CTaskSimpleRunAnim::CTaskSimpleRunAnim(AssocGroupId, AnimationId, float, int, char const*, bool)
    {"_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb", "IIFISB"}, // CTaskSimpleRunAnim::CTaskSimpleRunAnim(AssocGroupId, AnimationId, float, int, char const*, bool)
    {"_ZN30CTaskSimpleRunAnimLoopedMiddleC1E12AssocGroupId11AnimationIdfffib", "IIFFFIB"}, // CTaskSimpleRunAnimLoopedMiddle::CTaskSimpleRunAnimLoopedMiddle(AssocGroupId, AnimationId, float, float, float, int, bool)
    {"_ZN30CTaskSimpleRunAnimLoopedMiddleC2E12AssocGroupId11AnimationIdfffib", "IIFFFIB"}, // CTaskSimpleRunAnimLoopedMiddle::CTaskSimpleRunAnimLoopedMiddle(AssocGroupId, AnimationId, float, float, float, int, bool)
    {"_ZN30CTaskSimpleRunAnimLoopedMiddleC1EPKcS1_ifffib", "SSIFFFIB"}, // CTaskSimpleRunAnimLoopedMiddle::CTaskSimpleRunAnimLoopedMiddle(char const*, char const*, int, float, float, float, int, bool)
    {"_ZN30CTaskSimpleRunAnimLoopedMiddleC2EPKcS1_ifffib", "SSIFFFIB"}, // CTaskSimpleRunAnimLoopedMiddle::CTaskSimpleRunAnimLoopedMiddle(char const*, char const*, int, float, float, float, int, bool)
    {"_ZN23CTaskSimpleRunNamedAnimC1EPKcS1_ifibbbb", "SSIFIBBBB"}, // CTaskSimpleRunNamedAnim::CTaskSimpleRunNamedAnim(char const*, char const*, int, float, int, bool, bool, bool, bool)
    {"_ZN23CTaskSimpleRunNamedAnimC2EPKcS1_ifibbbb", "SSIFIBBBB"}, // CTaskSimpleRunNamedAnim::CTaskSimpleRunNamedAnim(char const*, char const*, int, float, int, bool, bool, bool, bool)
    {"_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffiiPKcb", "IIFFIISB"}, // CTaskSimpleRunTimedAnim::CTaskSimpleRunTimedAnim(AssocGroupId, AnimationId, float, float, int, int, char const*, bool)
    {"_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb", "IIFFIISB"}, // CTaskSimpleRunTimedAnim::CTaskSimpleRunTimedAnim(AssocGroupId, AnimationId, float, float, int, int, char const*, bool)
    {"_ZN29CTaskSimpleSetPedAsAutoDriverC1EP8CVehicle", "E"}, // CTaskSimpleSetPedAsAutoDriver::CTaskSimpleSetPedAsAutoDriver(CVehicle*)
    {"_ZN29CTaskSimpleSetPedAsAutoDriverC2EP8CVehicle", "E"}, // CTaskSimpleSetPedAsAutoDriver::CTaskSimpleSetPedAsAutoDriver(CVehicle*)
    {"_ZN23CTaskSimpleSlideToCoordC1ERK7CVectorffPKcS4_ifbi", "RFFSSIFBI"}, // CTaskSimpleSlideToCoord::CTaskSimpleSlideToCoord(CVector const&, float, float, char const*, char const*, int, float, bool, int)
    {"_ZN23CTaskSimpleSlideToCoordC2ERK7CVectorffPKcS4_ifbi", "RFFSSIFBI"}, // CTaskSimpleSlideToCoord::CTaskSimpleSlideToCoord(CVector const&, float, float, char const*, char const*, int, float, bool, int)
    {"_ZN22CTaskSimpleStealthKillC1EbP4CPed12AssocGroupId", "BEI"}, // CTaskSimpleStealthKill::CTaskSimpleStealthKill(bool, CPed*, AssocGroupId)
    {"_ZN22CTaskSimpleStealthKillC2EbP4CPed12AssocGroupId", "BEI"}, // CTaskSimpleStealthKill::CTaskSimpleStealthKill(bool, CPed*, AssocGroupId)
    {"_ZN15CTaskSimpleSwimC1EPK7CVectorP4CPed", "rE"}, // CTaskSimpleSwim::CTaskSimpleSwim(CVector const*, CPed*)
    {"_ZN15CTaskSimpleSwimC2EPK7CVectorP4CPed", "rE"}, // CTaskSimpleSwim::CTaskSimpleSwim(CVector const*, CPed*)
    {"_ZN23CTaskSimpleThrowControlC1EP7CEntityPK7CVector", "Er"}, // CTaskSimpleThrowControl::CTaskSimpleThrowControl(CEntity*, CVector const*)
    {"_ZN23CTaskSimpleThrowControlC2EP7CEntityPK7CVector", "Er"}, // CTaskSimpleThrowControl::CTaskSimpleThrowControl(CEntity*, CVector const*)
    {"_ZN26CTaskSimpleThrowProjectileC1EP7CEntity7CVector", "EV"}, // CTaskSimpleThrowProjectile::CTaskSimpleThrowProjectile(CEntity*, CVector)
    {"_ZN26CTaskSimpleThrowProjectileC2EP7CEntity7CVector", "EV"}, // CTaskSimpleThrowProjectile::CTaskSimpleThrowProjectile(CEntity*, CVector)
    {"_ZN24CTaskSimpleTriggerLookAtC1EP7CEntityii5RwV3dhfii", "EIIVBFII"}, // CTaskSimpleTriggerLookAt::CTaskSimpleTriggerLookAt(CEntity*, int, int, RwV3d, unsigned char, float, int, int)
    {"_ZN24CTaskSimpleTriggerLookAtC2EP7CEntityii5RwV3dhfii", "EIIVBFII"}, // CTaskSimpleTriggerLookAt::CTaskSimpleTriggerLookAt(CEntity*, int, int, RwV3d, unsigned char, float, int, int)
    {"_ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed", "E"}, // CTaskSimpleWaitUntilAreaCodesMatch::CTaskSimpleWaitUntilAreaCodesMatch(CPed*)
    {"_ZN34CTaskSimpleWaitUntilAreaCodesMatchC2EP4CPed", "E"}, // CTaskSimpleWaitUntilAreaCodesMatch::CTaskSimpleWaitUntilAreaCodesMatch(CPed*)
    {"_ZN30CTaskSimpleWaitUntilPedIsInCarC1EP4CPed", "E"}, // CTaskSimpleWaitUntilPedIsInCar::CTaskSimpleWaitUntilPedIsInCar(CPed*)
    {"_ZN30CTaskSimpleWaitUntilPedIsInCarC2EP4CPed", "E"}, // CTaskSimpleWaitUntilPedIsInCar::CTaskSimpleWaitUntilPedIsInCar(CPed*)
    {"_ZN31CTaskSimpleWaitUntilPedIsOutCarC1EP4CPedRK7CVector", "ER"}, // CTaskSimpleWaitUntilPedIsOutCar::CTaskSimpleWaitUntilPedIsOutCar(CPed*, CVector const&)
    {"_ZN31CTaskSimpleWaitUntilPedIsOutCarC2EP4CPedRK7CVector", "ER"}, // CTaskSimpleWaitUntilPedIsOutCar::CTaskSimpleWaitUntilPedIsOutCar(CPed*, CVector const&)
};

} // namespace

DT_TEST(tasks_wave7, tasks_w7_ctor_0,
        "_ZN20CTaskAllocatorAttackC1EP4CPediS1_",
        "_ZN20CTaskAllocatorAttackC2EP4CPediS1_",
        "_ZN24CTaskAllocatorKillOnFootC1EP4CPedi",
        "_ZN24CTaskAllocatorKillOnFootC2EP4CPedi",
        "_ZN30CTaskAllocatorKillThreatsBasicC1EP4CPed",
        "_ZN30CTaskAllocatorKillThreatsBasicC2EP4CPed",
        "_ZN32CTaskAllocatorKillThreatsDrivebyC1EP4CPed",
        "_ZN32CTaskAllocatorKillThreatsDrivebyC2EP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 0; k < 8; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_1,
        "_ZN21CTaskComplexArrestPedC1EP4CPed",
        "_ZN21CTaskComplexArrestPedC2EP4CPed",
        "_ZN32CTaskComplexAttractorPartnerWaitC1EbPK19CScriptedEffectPair",
        "_ZN32CTaskComplexAttractorPartnerWaitC2EbPK19CScriptedEffectPair",
        "_ZN23CTaskComplexAvoidEntityC1EiP7CEntityRK7CVector",
        "_ZN23CTaskComplexAvoidEntityC2EiP7CEntityRK7CVector",
        "_ZN39CTaskComplexAvoidOtherPedWhileWanderingC1EP4CPedRK7CVectori",
        "_ZN39CTaskComplexAvoidOtherPedWhileWanderingC2EP4CPedRK7CVectori") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 8; k < 16; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_2,
        "_ZN22CTaskComplexBeInCoupleC1EP4CPedhhhf",
        "_ZN22CTaskComplexBeInCoupleC2EP4CPedhhhf",
        "_ZN20CTaskComplexCarDriveC1EP8CVehicle",
        "_ZN20CTaskComplexCarDriveC2EP8CVehicle",
        "_ZN20CTaskComplexCarDriveC1EP8CVehiclefii",
        "_ZN20CTaskComplexCarDriveC2EP8CVehiclefii",
        "_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif",
        "_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 16; k < 24; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_3,
        "_ZN31CTaskComplexCarSlowBeDraggedOutC1EP8CVehicleib",
        "_ZN31CTaskComplexCarSlowBeDraggedOutC2EP8CVehicleib",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpC1EP8CVehiclei",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpC2EP8CVehiclei",
        "_ZN16CTaskComplexChatC1EhP4CPedis",
        "_ZN16CTaskComplexChatC2EhP4CPedis",
        "_ZN20CTaskComplexCopInCarC1EP8CVehicleP4CPedS3_b",
        "_ZN20CTaskComplexCopInCarC2EP8CVehicleP4CPedS3_b") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 24; k < 32; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_4,
        "_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj",
        "_ZN22CTaskComplexDestroyCarC2EP8CVehiclejjj",
        "_ZN27CTaskComplexDestroyCarArmedC1EP8CVehiclejjj",
        "_ZN27CTaskComplexDestroyCarArmedC2EP8CVehiclejjj",
        "_ZN27CTaskComplexDestroyCarMeleeC1EP8CVehicle",
        "_ZN27CTaskComplexDestroyCarMeleeC2EP8CVehicle",
        "_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib",
        "_ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 32; k < 40; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_5,
        "_ZN26CTaskComplexDragPedFromCarC1EP4CPedi",
        "_ZN26CTaskComplexDragPedFromCarC2EP4CPedi",
        "_ZN26CTaskComplexDriveFireTruckC1EP8CVehicleP4CPedb",
        "_ZN26CTaskComplexDriveFireTruckC2EP8CVehicleP4CPedb",
        "_ZN27CTaskComplexDrivePointRouteC1EP8CVehicleRK11CPointRoutefiifi",
        "_ZN27CTaskComplexDrivePointRouteC2EP8CVehicleRK11CPointRoutefiifi",
        "_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVectorfiifi",
        "_ZN24CTaskComplexDriveToPointC2EP8CVehicleRK7CVectorfiifi") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 40; k < 48; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_6,
        "_ZN29CTaskComplexEnterBoatAsDriverC1EP8CVehicle",
        "_ZN29CTaskComplexEnterBoatAsDriverC2EP8CVehicle",
        "_ZN20CTaskComplexEnterCarC2EP8CVehiclebbbb",
        "_ZN33CTaskComplexEnterCarAsDriverTimedC1EP8CVehiclei",
        "_ZN33CTaskComplexEnterCarAsDriverTimedC2EP8CVehiclei",
        "_ZN36CTaskComplexEnterCarAsPassengerTimedC1EP8CVehicleiib",
        "_ZN36CTaskComplexEnterCarAsPassengerTimedC2EP8CVehicleiib",
        "_ZN35CTaskComplexEnterCarAsPassengerWaitC1EP8CVehicleP4CPedbi") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 48; k < 56; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_7,
        "_ZN35CTaskComplexEnterCarAsPassengerWaitC2EP8CVehicleP4CPedbi",
        "_ZN24CTaskComplexEvasiveCowerC1EP7CEntityRK7CVector",
        "_ZN24CTaskComplexEvasiveCowerC2EP7CEntityRK7CVector",
        "_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb",
        "_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb",
        "_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector",
        "_ZN23CTaskComplexEvasiveStepC2EP7CEntityRK7CVector",
        "_ZN18CTaskComplexFacialC1Ev") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 56; k < 64; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_8,
        "_ZN18CTaskComplexFacialC2Ev",
        "_ZN24CTaskComplexFallAndGetUpC1Eii",
        "_ZN24CTaskComplexFallAndGetUpC2Eii",
        "_ZN27CTaskComplexFallAndStayDownC1Ei",
        "_ZN27CTaskComplexFallAndStayDownC2Ei",
        "_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif",
        "_ZN24CTaskComplexFleeAnyMeansC2EP7CEntitybfiiifif",
        "_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 64; k < 72; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_9,
        "_ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif",
        "_ZN24CTaskComplexFleeShootingC1EP7CEntitybfiiiif",
        "_ZN24CTaskComplexFleeShootingC2EP7CEntitybfiiiif",
        "_ZN32CTaskComplexFollowLeaderAnyMeansC1EP9CPedGroupP4CPedRK7CVector",
        "_ZN32CTaskComplexFollowLeaderAnyMeansC2EP9CPedGroupP4CPedRK7CVector",
        "_ZN35CTaskComplexFollowLeaderInFormationC1EP9CPedGroupP4CPedRK7CVectorf",
        "_ZN35CTaskComplexFollowLeaderInFormationC2EP9CPedGroupP4CPedRK7CVectorf",
        "_ZN35CTaskComplexFollowLeaderInFormationC1EP9CPedGroupP4CPediif") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 72; k < 80; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_10,
        "_ZN35CTaskComplexFollowLeaderInFormationC2EP9CPedGroupP4CPediif",
        "_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib",
        "_ZN27CTaskComplexFollowNodeRouteC2EiRK7CVectorfffbib",
        "_ZN29CTaskComplexFollowPatrolRouteC1EiRK12CPatrolRouteiff",
        "_ZN29CTaskComplexFollowPatrolRouteC2EiRK12CPatrolRouteiff",
        "_ZN30CTaskComplexFollowPedFootstepsC1EP4CPed",
        "_ZN30CTaskComplexFollowPedFootstepsC2EP4CPed",
        "_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 80; k < 88; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_11,
        "_ZN28CTaskComplexFollowPointRouteC2EiRK11CPointRouteiffbbb",
        "_ZN25CTaskComplexGetOnBoatSeatC1EP8CVehicle",
        "_ZN25CTaskComplexGetOnBoatSeatC2EP8CVehicle",
        "_ZN26CTaskComplexGoPickUpEntityC1EP7CEntity12AssocGroupId",
        "_ZN26CTaskComplexGoPickUpEntityC2EP7CEntity12AssocGroupId",
        "_ZN33CTaskComplexGoToBoatSteeringWheelC1EP8CVehicle",
        "_ZN33CTaskComplexGoToBoatSteeringWheelC2EP8CVehicle",
        "_ZN36CTaskComplexGoToCarDoorAndStandStillC1EP8CVehicleibifffi") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 88; k < 96; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_12,
        "_ZN36CTaskComplexGoToCarDoorAndStandStillC2EP8CVehicleibifffi",
        "_ZN27CTaskComplexGoToPointAimingC1EiRK7CVectorP7CEntityS0_ff",
        "_ZN27CTaskComplexGoToPointAimingC2EiRK7CVectorP7CEntityS0_ff",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingC1EiRK7CVectorffff",
        "_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeadingC2EiRK7CVectorffff",
        "_ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorP8CVehiclefi",
        "_ZN29CTaskComplexGoToPointAnyMeansC2EiRK7CVectorP8CVehiclefi",
        "_ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorfi") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 96; k < 104; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_13,
        "_ZN29CTaskComplexGoToPointAnyMeansC2EiRK7CVectorfi",
        "_ZN27CTaskComplexGotoDoorAndOpenC1EP7CObject",
        "_ZN27CTaskComplexGotoDoorAndOpenC2EP7CObject",
        "_ZN27CTaskComplexGotoDoorAndOpenC1ERK7CVectorS2_",
        "_ZN27CTaskComplexGotoDoorAndOpenC2ERK7CVectorS2_",
        "_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed",
        "_ZN30CTaskComplexInvestigateDeadPedC2EP4CPed",
        "_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 104; k < 112; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_14,
        "_ZN34CTaskComplexInvestigateDisturbanceC2ERK7CVectorP7CEntity",
        "_ZN24CTaskComplexKillCriminalC1EP4CPedb",
        "_ZN24CTaskComplexKillCriminalC2EP4CPedb",
        "_ZN27CTaskComplexKillPedFromBoatC1EP4CPed",
        "_ZN27CTaskComplexKillPedFromBoatC2EP4CPed",
        "_ZN30CTaskComplexKillPedGroupOnFootC1EiP4CPed",
        "_ZN30CTaskComplexKillPedGroupOnFootC2EiP4CPed",
        "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 112; k < 120; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_15,
        "_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji",
        "_ZN30CTaskComplexKillPedOnFootMeleeC1EP4CPed",
        "_ZN30CTaskComplexKillPedOnFootMeleeC2EP4CPed",
        "_ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed",
        "_ZN32CTaskComplexKillPedOnFootStealthC2EP4CPed",
        "_ZN21CTaskComplexLeaveBoatC1EP8CVehiclei",
        "_ZN21CTaskComplexLeaveBoatC2EP8CVehiclei",
        "_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 120; k < 128; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_16,
        "_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb",
        "_ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib",
        "_ZN27CTaskComplexLeaveCarAndFleeC2EP8CVehicleRK7CVectoriib",
        "_ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib",
        "_ZN29CTaskComplexLeaveCarAndWanderC2EP8CVehicleiib",
        "_ZN35CTaskComplexLeaveCarAsPassengerWaitC1EP8CVehicle",
        "_ZN35CTaskComplexLeaveCarAsPassengerWaitC2EP8CVehicle",
        "_ZN32CTaskComplexMedicTreatInjuredPedC1EP8CVehicleP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 128; k < 136; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_17,
        "_ZN32CTaskComplexMedicTreatInjuredPedC2EP8CVehicleP4CPedb",
        "_ZN19CTaskComplexPartnerC2EPcP4CPedhfhi7CVector",
        "_ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector",
        "_ZN23CTaskComplexPartnerChatC2EPcP4CPedhfihh7CVector",
        "_ZN22CTaskComplexPassObjectC1EP4CPedh",
        "_ZN22CTaskComplexPassObjectC2EP4CPedh",
        "_ZN29CTaskComplexProstituteSolicitC1EP4CPed",
        "_ZN29CTaskComplexProstituteSolicitC2EP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 136; k < 144; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_18,
        "_ZN25CTaskComplexReactToAttackC1E11eWeaponTypeP7CEntityfi14ePedPieceTypes",
        "_ZN25CTaskComplexReactToAttackC2E11eWeaponTypeP7CEntityfi14ePedPieceTypes",
        "_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed",
        "_ZN29CTaskComplexReactToGunAimedAtC2EP4CPed",
        "_ZN20CTaskComplexRoadRageC1EP4CPed",
        "_ZN20CTaskComplexRoadRageC2EP4CPed",
        "_ZN32CTaskComplexScreamInCarThenLeaveC1EP8CVehiclei",
        "_ZN32CTaskComplexScreamInCarThenLeaveC2EP8CVehiclei") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 144; k < 152; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_19,
        "_ZN36CTaskComplexSeekCoverUntilTargetDeadC1EP4CPed",
        "_ZN36CTaskComplexSeekCoverUntilTargetDeadC2EP4CPed",
        "_ZN36CTaskComplexSeekCoverUntilTargetDeadC1Ei",
        "_ZN36CTaskComplexSeekCoverUntilTargetDeadC2Ei",
        "_ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff",
        "_ZN28CTaskComplexSeekEntityAimingC2EP7CEntityff",
        "_ZN24CTaskComplexShuffleSeatsC1EP8CVehicle",
        "_ZN24CTaskComplexShuffleSeatsC2EP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 152; k < 160; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_20,
        "_ZN23CTaskComplexSignalAtPedC1EP4CPedih",
        "_ZN23CTaskComplexSignalAtPedC2EP4CPedih",
        "_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
        "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
        "_ZN22CTaskComplexStareAtPedC1EP9CPedGroupP4CPedi",
        "_ZN22CTaskComplexStareAtPedC2EP9CPedGroupP4CPedi",
        "_ZN20CTaskComplexStealCarC1EP8CVehicle",
        "_ZN20CTaskComplexStealCarC2EP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 160; k < 168; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_21,
        "_ZN20CTaskComplexSunbatheC1EP7CObjectb",
        "_ZN20CTaskComplexSunbatheC2EP7CObjectb",
        "_ZN23CTaskComplexTrackEntityC1EP7CEntity7CVectorhiffh",
        "_ZN23CTaskComplexTrackEntityC2EP7CEntity7CVectorhiffh",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoordC2EP7CEntityff",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoordC1ERK7CVectorff",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoordC2ERK7CVectorff") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 168; k < 176; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_22,
        "_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity",
        "_ZN21CTaskComplexUseEffectC2EP9C2dEffectP7CEntity",
        "_ZN32CTaskComplexUseScriptedAttractorC1EPK13CPedAttractor",
        "_ZN32CTaskComplexUseScriptedAttractorC2EPK13CPedAttractor",
        "_ZN23CTaskComplexUseSwatRopeC1EiP5CHeli",
        "_ZN23CTaskComplexUseSwatRopeC2EiP5CHeli",
        "_ZN25CTaskComplexWaitForBackupC1EP4CPedS1_f",
        "_ZN25CTaskComplexWaitForBackupC2EP4CPedS1_f") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 176; k < 184; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_23,
        "_ZN22CTaskComplexWaitForPedC1EP4CPedfih",
        "_ZN22CTaskComplexWaitForPedC2EP4CPedfih",
        "_ZN28CTaskComplexWalkAlongsidePedC1EP4CPedf",
        "_ZN28CTaskComplexWalkAlongsidePedC2EP4CPedf",
        "_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiP7CEntityRK7CVectorS4_S4_b",
        "_ZN36CTaskComplexWalkRoundBuildingAttemptC2EiP7CEntityRK7CVectorS4_S4_b",
        "_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiRK7CVectorS2_S2_b",
        "_ZN36CTaskComplexWalkRoundBuildingAttemptC2EiRK7CVectorS2_S2_b") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 184; k < 192; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_24,
        "_ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi",
        "_ZN24CTaskComplexWalkRoundCarC2EiRK7CVectorPK8CVehiclebi",
        "_ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity",
        "_ZN27CTaskComplexWalkRoundObjectC2EiRK7CVectorP7CEntity",
        "_ZN18CTaskGangHasslePedC1EP4CPediii",
        "_ZN18CTaskGangHasslePedC2EP4CPediii",
        "_ZN22CTaskGangHassleVehicleC1EP8CVehicleihff",
        "_ZN22CTaskGangHassleVehicleC2EP8CVehicleihff") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 192; k < 200; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_25,
        "_ZN23CTaskGoToVehicleAndLeanC1EP8CVehiclei",
        "_ZN23CTaskGoToVehicleAndLeanC2EP8CVehiclei",
        "_ZN21CTaskInteriorBeInShopC1EP15InteriorGroup_c",
        "_ZN21CTaskInteriorBeInShopC2EP15InteriorGroup_c",
        "_ZN18CTaskLeanOnVehicleC1EP7CEntityih",
        "_ZN18CTaskLeanOnVehicleC2EP7CEntityih",
        "_ZN35CTaskSimpleAffectSecondaryBehaviourC1EbiP5CTask",
        "_ZN35CTaskSimpleAffectSecondaryBehaviourC2EbiP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 200; k < 208; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_26,
        "_ZN20CTaskSimpleArrestPedC1EP4CPed",
        "_ZN20CTaskSimpleArrestPedC2EP4CPed",
        "_ZN16CTaskSimpleBeHitC1EP4CPed14ePedPieceTypesii",
        "_ZN16CTaskSimpleBeHitC2EP4CPed14ePedPieceTypesii",
        "_ZN21CTaskSimpleBikeJackedC1EP8CVehicleiiP4CPedb",
        "_ZN21CTaskSimpleBikeJackedC2EP8CVehicleiiP4CPedb",
        "_ZN19CTaskSimpleCarAlignC1EP8CVehicleRK7CVectoriP28CTaskUtilityLineUpPedWithCar",
        "_ZN19CTaskSimpleCarAlignC2EP8CVehicleRK7CVectoriP28CTaskUtilityLineUpPedWithCar") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 208; k < 216; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_27,
        "_ZN33CTaskSimpleCarCloseDoorFromInsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN33CTaskSimpleCarCloseDoorFromInsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN34CTaskSimpleCarCloseDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN34CTaskSimpleCarCloseDoorFromOutsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb",
        "_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtilityLineUpPedWithCarb",
        "_ZN21CTaskSimpleCarFallOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN21CTaskSimpleCarFallOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 216; k < 224; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_28,
        "_ZN25CTaskSimpleCarForcePedOutC1EP8CVehiclei",
        "_ZN25CTaskSimpleCarForcePedOutC2EP8CVehiclei",
        "_ZN19CTaskSimpleCarGetInC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN19CTaskSimpleCarGetInC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN20CTaskSimpleCarGetOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN20CTaskSimpleCarGetOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN21CTaskSimpleCarJumpOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN21CTaskSimpleCarJumpOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 224; k < 232; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_29,
        "_ZN33CTaskSimpleCarOpenDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb",
        "_ZN33CTaskSimpleCarOpenDoorFromOutsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb",
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar",
        "_ZN30CTaskSimpleCarSetPedInAsDriverC2EP8CVehicleP28CTaskUtilityLineUpPedWithCar",
        "_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN33CTaskSimpleCarSetPedInAsPassengerC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 232; k < 240; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_30,
        "_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib",
        "_ZN23CTaskSimpleCarSetPedOutC2EP8CVehicleib",
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOutC1EP8CVehiclei",
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOutC2EP8CVehiclei",
        "_ZN21CTaskSimpleCarShuffleC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN21CTaskSimpleCarShuffleC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN30CTaskSimpleCarSlowBeDraggedOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb",
        "_ZN30CTaskSimpleCarSlowBeDraggedOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 240; k < 248; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_31,
        "_ZN28CTaskSimpleCarSlowDragPedOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb",
        "_ZN28CTaskSimpleCarSlowDragPedOutC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb",
        "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC1EP8CVehicleii",
        "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC2EP8CVehicleii",
        "_ZN28CTaskSimpleCarWaitToSlowDownC1EP8CVehiclei",
        "_ZN28CTaskSimpleCarWaitToSlowDownC2EP8CVehiclei",
        "_ZN18CTaskSimpleChokingC1EP4CPedh",
        "_ZN18CTaskSimpleChokingC2EP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 248; k < 256; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_32,
        "_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab",
        "_ZN16CTaskSimpleClimbC2EP7CEntityRK7CVectorfhab",
        "_ZN14CTaskSimpleDieC1E12AssocGroupId11AnimationIdff",
        "_ZN14CTaskSimpleDieC2E12AssocGroupId11AnimationIdff",
        "_ZN14CTaskSimpleDieC1EP19CAnimBlendHierarchyiff",
        "_ZN14CTaskSimpleDieC2EP19CAnimBlendHierarchyiff",
        "_ZN14CTaskSimpleDieC1EPKcS1_iff",
        "_ZN14CTaskSimpleDieC2EPKcS1_iff") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 256; k < 264; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_33,
        "_ZN33CTaskSimpleDuckWhileShotsWhizzingC1Et",
        "_ZN33CTaskSimpleDuckWhileShotsWhizzingC2Et",
        "_ZN22CTaskSimpleEvasiveDiveC1EP8CVehicle",
        "_ZN22CTaskSimpleEvasiveDiveC2EP8CVehicle",
        "_ZN22CTaskSimpleEvasiveStepC1EP7CEntity",
        "_ZN22CTaskSimpleEvasiveStepC2EP7CEntity",
        "_ZN26CTaskSimpleFightingControlC1EP7CEntityff",
        "_ZN26CTaskSimpleFightingControlC2EP7CEntityff") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 264; k < 272; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_34,
        "_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab",
        "_ZN22CTaskSimpleGangDriveByC2EP7CEntityPK7CVectorfaab",
        "_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi",
        "_ZN21CTaskSimpleGunControlC2EP7CEntityPK7CVectorS4_asi",
        "_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb",
        "_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb",
        "_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyi",
        "_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyi") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 272; k < 280; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_35,
        "_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhhPKcS6_i",
        "_ZN21CTaskSimpleHoldEntityC2EP7CEntityPK7CVectorhhPKcS6_i",
        "_ZN18CTaskSimpleIKChainC1EPci5RwV3diP7CEntityiS1_fii",
        "_ZN18CTaskSimpleIKChainC2EPci5RwV3diP7CEntityiS1_fii",
        "_ZN19CTaskSimpleIKLookAtC1EPcP7CEntityii5RwV3dhfii",
        "_ZN19CTaskSimpleIKLookAtC2EPcP7CEntityii5RwV3dhfii",
        "_ZN21CTaskSimpleIKPointArmC1EPciP7CEntityi5RwV3dfi",
        "_ZN21CTaskSimpleIKPointArmC2EPciP7CEntityi5RwV3dfi") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 280; k < 288; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_36,
        "_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity",
        "_ZN18CTaskSimpleJetPackC2EPK7CVectorfiP7CEntity",
        "_ZN21CTaskSimplePickUpBikeC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN21CTaskSimplePickUpBikeC2EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
        "_ZN23CTaskSimplePickUpEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf",
        "_ZN23CTaskSimplePickUpEntityC2EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf",
        "_ZN23CTaskSimplePickUpEntityC1EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif",
        "_ZN23CTaskSimplePickUpEntityC2EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 288; k < 296; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_37,
        "_ZN23CTaskSimplePickUpEntityC1EP7CEntityPK7CVectorhhPKcS6_if",
        "_ZN23CTaskSimplePickUpEntityC2EP7CEntityPK7CVectorhhPKcS6_if",
        "_ZN23CTaskSimplePlayerOnFootC1Ev",
        "_ZN23CTaskSimplePlayerOnFootC2Ev",
        "_ZN24CTaskSimplePutDownEntityC1Ev",
        "_ZN24CTaskSimplePutDownEntityC2Ev",
        "_ZN24CTaskSimplePutDownEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf",
        "_ZN24CTaskSimplePutDownEntityC2EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdf") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 296; k < 304; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_38,
        "_ZN24CTaskSimplePutDownEntityC1EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif",
        "_ZN24CTaskSimplePutDownEntityC2EP7CEntityPK7CVectorhhP10CAnimBlockP19CAnimBlendHierarchyif",
        "_ZN24CTaskSimplePutDownEntityC1EP7CEntityPK7CVectorhhPKcS6_if",
        "_ZN24CTaskSimplePutDownEntityC2EP7CEntityPK7CVectorhhPKcS6_if",
        "_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfiPKcb",
        "_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb",
        "_ZN30CTaskSimpleRunAnimLoopedMiddleC1E12AssocGroupId11AnimationIdfffib",
        "_ZN30CTaskSimpleRunAnimLoopedMiddleC2E12AssocGroupId11AnimationIdfffib") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 304; k < 312; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_39,
        "_ZN30CTaskSimpleRunAnimLoopedMiddleC1EPKcS1_ifffib",
        "_ZN30CTaskSimpleRunAnimLoopedMiddleC2EPKcS1_ifffib",
        "_ZN23CTaskSimpleRunNamedAnimC1EPKcS1_ifibbbb",
        "_ZN23CTaskSimpleRunNamedAnimC2EPKcS1_ifibbbb",
        "_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffiiPKcb",
        "_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb",
        "_ZN29CTaskSimpleSetPedAsAutoDriverC1EP8CVehicle",
        "_ZN29CTaskSimpleSetPedAsAutoDriverC2EP8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 312; k < 320; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_40,
        "_ZN23CTaskSimpleSlideToCoordC1ERK7CVectorffPKcS4_ifbi",
        "_ZN23CTaskSimpleSlideToCoordC2ERK7CVectorffPKcS4_ifbi",
        "_ZN22CTaskSimpleStealthKillC1EbP4CPed12AssocGroupId",
        "_ZN22CTaskSimpleStealthKillC2EbP4CPed12AssocGroupId",
        "_ZN15CTaskSimpleSwimC1EPK7CVectorP4CPed",
        "_ZN15CTaskSimpleSwimC2EPK7CVectorP4CPed",
        "_ZN23CTaskSimpleThrowControlC1EP7CEntityPK7CVector",
        "_ZN23CTaskSimpleThrowControlC2EP7CEntityPK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 320; k < 328; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_41,
        "_ZN26CTaskSimpleThrowProjectileC1EP7CEntity7CVector",
        "_ZN26CTaskSimpleThrowProjectileC2EP7CEntity7CVector",
        "_ZN24CTaskSimpleTriggerLookAtC1EP7CEntityii5RwV3dhfii",
        "_ZN24CTaskSimpleTriggerLookAtC2EP7CEntityii5RwV3dhfii",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatchC2EP4CPed",
        "_ZN30CTaskSimpleWaitUntilPedIsInCarC1EP4CPed",
        "_ZN30CTaskSimpleWaitUntilPedIsInCarC2EP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 328; k < 336; ++k) runEntry(c, kEntries[k], g);
}
DT_TEST(tasks_wave7, tasks_w7_ctor_42,
        "_ZN31CTaskSimpleWaitUntilPedIsOutCarC1EP4CPedRK7CVector",
        "_ZN31CTaskSimpleWaitUntilPedIsOutCarC2EP4CPedRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    for (int k = 336; k < 338; ++k) runEntry(c, kEntries[k], g);
}
