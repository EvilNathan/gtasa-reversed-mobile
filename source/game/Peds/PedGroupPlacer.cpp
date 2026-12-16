// CPedGroupPlacer reimplementation from the arm64
// disassembly of the locked target build. Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Already-reversed externals reached via asm labels with the
// original mangled names: CCamera::IsSphereVisible,
// CPopulation::{PedCreationDistMultiplier,
// ChooseGangOccupation, AddPed, RemovePed},
// CWorld::{FindGroundZFor3DCoord, GetIsLineOfSightClear},
// CVisibilityPlugins::SetClumpAlpha,
// CGeneral::GetRadianAngleBetweenPoints, CTask::operator
// new, CTaskComplexBeInGroup/CTaskComplexWanderGang ctors
// and CTaskManager::SetTask. Not yet reversed: FindPlayerPed
// and CPedPlacement::IsPositionClearForPed. Group claim and
// default-allocator install are CPedGroups::AddGroup /
// CPedGroupIntelligence::SetDefaultTaskAllocator, both
// inlined at every site here (TERAMATI: scan+mark+flush,
// resp. store+FlushTasks+allocator vtable slot 0 with
// m_pPedGroup/nullptr), so the real methods are called.
//
// Raw field offsets (TERAMATI): ped matrix +0x18 (pos at
// matrix+0x30, else inline pos +0x8), clump +0x20,
// m_pPedIntelligence +0x538 (task manager at +0x8 of it),
// heading floats +0x6C4/+0x6C8 (names INFERENSI);
// CBaseModelInfo m_pRwObject +0x40, m_pColModel +0x30 with
// a float radius at colModel+0x24 (name INFERENSI).
//
// Quirks kept:
// - A claimed group is never released on failure: the
//   active flag stays set and the group stays flushed even
//   when placement then returns false. Formation claims
//   before any check (and has no num<2 check at all: num
//   <= 1 still places a lone leader and returns true);
//   chat/random check num<2 first, before claiming.
// - The visible-too-close gate uses a 3.0 sphere and the
//   2D distance to the player against
//   PedCreationDistMultiplier()*42.5 (strict <).
// - Spawn z is max(pos.z, groundZ+1); formation followers
//   are removed only when |z-leaderZ| > 1, chat/random
//   candidates rejected when |z-firstZ| >= 1.
// - Chat/random ignore IsPositionClearForPed's return for
//   the per-ped check and instead scan its 9 entity slots:
//   any non-null entity that is not already a placed ped
//   blocks the candidate (so with zero placed peds any
//   entity blocks). AddPed failure there still calls
//   RemovePed(nullptr).
// - Every spawned chat/random ped (leader included) and
//   every formation follower gets SetClumpAlpha(clump, 0);
//   the formation leader does not. Chat/random also store
//   the centre-facing heading angle (argument order
//   TERAMATI) into both heading floats.
// - Chat/random keep the first candidate's spawn pos for
//   LOS/z checks even if that candidate is then rejected;
//   if its ground check fails the original reads
//   uninitialised stack there (BELUM TERBUKTI value), here
//   firstPos stays (0,0,0) — deliberate deviation, only in
//   that already-undefined case.
// - No clamp anywhere: num > 8 overflows the CPed*[8]
//   stack array, formation reads ms_offsets[num-1] past
//   its 8 entries, and a -1 model from ChooseGangOccupation
//   indexes ms_modelInfoPtrs[-1]. Kept as-is; do not call
//   with num > 8.
// - Random gives every ped (leader included) a
//   WanderGang(4, dir 0..7, 5000, true, ms_fTargetRadius)
//   task in slot 4 plus BeInGroup(group, false) in slot 3;
//   formation/chat give the leader BeInGroup(group, true)
//   and followers BeInGroup(group, false), slot 3 only.
//   Membership/intelligence Process run after each add.

#include "PedGroupPlacer.h"

#include "../Core/Vector.h"
#include "PedGroups.h" // CPedGroup, CPedGroups, membership,
                       // intelligence (canonical headers)

#include <cmath>
#include <cstddef>
#include <cstdlib>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

const int32 CPedGroupPlacer::ms_minGangSize = 1;
const int32 CPedGroupPlacer::ms_maxGangSize = 5;

// Already reversed:
EXT(bool, ext_IsSphereVisible,
    "_ZN7CCamera15IsSphereVisibleERK7CVectorf",
    (void*, const CVector&, float));
EXT(float, ext_PedCreationDistMultiplier,
    "_ZN11CPopulation25PedCreationDistMultiplierEv", ());
EXT(float, ext_FindGroundZFor3DCoord,
    "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
    (float, float, float, bool*, void**));
EXT(int32, ext_ChooseGangOccupation,
    "_ZN11CPopulation20ChooseGangOccupationEi", (int32));
EXT(void*, ext_AddPed,
    "_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb",
    (ePedType, uint32, const CVector&, bool));
EXT(void, ext_RemovePed, "_ZN11CPopulation9RemovePedEP4CPed",
    (void*));
EXT(bool, ext_GetIsLineOfSightClear,
    "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
    (const CVector&, const CVector&, bool, bool, bool, bool,
     bool, bool, bool));
EXT(void, ext_SetClumpAlpha,
    "_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi",
    (void*, int32));
EXT(float, ext_GetRadianAngleBetweenPoints,
    "_ZN8CGeneral27GetRadianAngleBetweenPointsEffff",
    (float, float, float, float));
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (std::size_t));
EXT(void, ext_BeInGroupCtor, "_ZN21CTaskComplexBeInGroupC1Eib",
    (void*, int32, bool));
EXT(void, ext_WanderGangCtor,
    "_ZN22CTaskComplexWanderGangC1Eihibf",
    (void*, int32, uint8, int32, bool, float));
EXT(void, ext_SetTask, "_ZN12CTaskManager7SetTaskEP5CTaskib",
    (void*, void*, int32, bool));
// Not yet reversed:
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(bool, ext_IsPositionClearForPed,
    "_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfiPP7CEntityhhh",
    (const CVector&, float, int32, void**, uint8, uint8,
     uint8));

EXTV(char, ext_TheCamera, "TheCamera");
extern void* ext_msModelInfoPtrs[]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
// CVector2D[8] standing offsets, stride 8 (TERAMATI; the
// CFollowLeaderOffSets layout in
// Task/TaskComplexFollowLeaderInFormation.h).
extern float ext_msOffsets[]
    __asm__("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
EXTV(char, ext_followAnyMeansAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE");
EXTV(char, ext_standStillAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE");
EXTV(char, ext_randomAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE");
EXTV(float, ext_wanderTargetRadius,
     "_ZN18CTaskComplexWander16ms_fTargetRadiusE");

namespace {

template <typename T>
T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

CVector& pedPos(void* ped) {
    void* matrix = at<void*>(ped, 0x18);
    return matrix ? at<CVector>(matrix, 0x30)
                  : at<CVector>(ped, 0x8);
}

bool modelLoaded(int32 model) {
    return at<void*>(ext_msModelInfoPtrs[model], 0x40) != nullptr;
}

float colRadius(int32 model) {
    void* colModel = at<void*>(ext_msModelInfoPtrs[model], 0x30);
    return at<float>(colModel, 0x24);
}

// Visible and closer than the creation distance: refuse.
bool visibleTooClose(const CVector& pos) {
    if (!ext_IsSphereVisible(&ext_TheCamera, pos, 3.0f))
        return false;
    void* player = ext_FindPlayerPed(-1);
    const CVector& playerPos = pedPos(player);
    float dx = pos.x - playerPos.x;
    float dy = pos.y - playerPos.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    return dist < ext_PedCreationDistMultiplier() * 42.5f;
}

bool positionClear(const CVector& pos, float radius) {
    return ext_IsPositionClearForPed(pos, radius, -1, nullptr,
                                     1, 1, 1);
}

// Ground-snapped spawn z; false when no ground hit.
bool spawnZ(const CVector& pos, float& z) {
    bool hit = false;
    float ground = ext_FindGroundZFor3DCoord(
        pos.x, pos.y, pos.z + 1.0f, &hit, nullptr);
    if (!hit)
        return false;
    z = std::fmax(pos.z, ground + 1.0f);
    return true;
}

bool lineOfSightClear(const CVector& from, const CVector& to) {
    return ext_GetIsLineOfSightClear(from, to, true, false,
                                     false, false, false, false,
                                     false);
}

void setBeInGroupTask(void* ped, int32 groupId, bool leader) {
    void* task = ext_TaskNew(0x48);
    ext_BeInGroupCtor(task, groupId, leader);
    void* intelligence = at<void*>(ped, 0x538);
    ext_SetTask(static_cast<uint8*>(intelligence) + 0x8, task,
                3, false);
}

// Formation/chat tail: allocator, leader, then followers,
// Process after each membership change. Always true.
bool finishGroup(CPedGroup& group, int32 groupId,
                 const char* allocator, CPed** peds,
                 int32 count) {
    group.m_intelligence.SetDefaultTaskAllocator(
        reinterpret_cast<const CPedGroupDefaultTaskAllocator*>(
            allocator));
    group.m_membership.SetLeader(peds[0]);
    group.m_membership.Process();
    group.m_intelligence.Process();
    setBeInGroupTask(peds[0], groupId, true);
    for (int32 i = 1; i < count; i++) {
        group.m_membership.AddFollower(peds[i]);
        group.m_membership.Process();
        group.m_intelligence.Process();
        setBeInGroupTask(peds[i], groupId, false);
    }
    return true;
}

// Chat/random shared body; only the allocator and the tail
// differ (TERAMATI: the placement loops are identical).
bool placeCircleGroup(ePedType type, int32 num,
                      const CVector& pos, bool random) {
    if (num < 2)
        return false;
    int32 groupId = CPedGroups::AddGroup();
    if (groupId < 0)
        return false;
    CPedGroup& group = CPedGroups::ms_groups[groupId];

    float step = 6.28318548f / static_cast<float>(num);
    float radius =
        std::sqrt(0.5f / (1.0f - std::cos(step)));
    if (visibleTooClose(pos))
        return false;
    if (!positionClear(pos, radius))
        return false;

    CPed* peds[8];
    int32 count = 0;
    CVector firstPos;
    for (int32 i = 0; i != num; i++) {
        // Jitter in [-0.2, 0.2): rand() / 2^31, fmadd-exact.
        float angleJitter = std::fma(
            static_cast<float>(std::rand()) *
                (1.0f / 2147483648.0f),
            0.4f, -0.2f);
        float angle = std::fma(step, static_cast<float>(i),
                               step * angleJitter);
        float radiusJitter = std::fma(
            static_cast<float>(std::rand()) *
                (1.0f / 2147483648.0f),
            0.4f, -0.2f);
        float r = std::fma(radius, radiusJitter, radius);
        CVector spawn(pos.x + std::cos(angle) * r,
                      pos.y + std::sin(angle) * r, pos.z);
        if (!spawnZ(spawn, spawn.z))
            continue;
        if (i == 0)
            firstPos = spawn;
        int32 model =
            ext_ChooseGangOccupation(static_cast<int32>(type) - 7);
        if (!modelLoaded(model))
            continue;
        void* entities[9] = {};
        // Return value ignored (quirk); the slots decide.
        ext_IsPositionClearForPed(spawn, colRadius(model), 9,
                                  entities, 1, 1, 1);
        bool blocked = false;
        for (void* entity : entities) {
            if (!entity)
                continue;
            bool placed = false;
            for (int32 j = 0; j < count; j++)
                if (entity == peds[j])
                    placed = true;
            if (!placed)
                blocked = true;
        }
        bool clear = !blocked;
        if (i != 0) {
            clear = clear &&
                    lineOfSightClear(spawn, firstPos) &&
                    std::fabs(spawn.z - firstPos.z) < 1.0f;
        }
        if (!clear)
            continue;
        void* ped = ext_AddPed(type, static_cast<uint32>(model),
                               spawn, false);
        if (!ped) {
            ext_RemovePed(ped); // RemovePed(nullptr): quirk
            continue;
        }
        peds[count++] = static_cast<CPed*>(ped);
        float heading = ext_GetRadianAngleBetweenPoints(
            pos.x, pos.y, spawn.x, spawn.y);
        at<float>(ped, 0x6C4) = heading;
        at<float>(ped, 0x6C8) = heading;
        ext_SetClumpAlpha(at<void*>(ped, 0x20), 0);
    }
    if (count < 1)
        return false;

    if (!random)
        return finishGroup(group, groupId,
                           &ext_standStillAllocator, peds,
                           count);

    group.m_intelligence.SetDefaultTaskAllocator(
        reinterpret_cast<const CPedGroupDefaultTaskAllocator*>(
            &ext_randomAllocator));
    for (int32 i = 0; i < count; i++) {
        void* ped = peds[i];
        if (i == 0)
            group.m_membership.SetLeader(peds[i]);
        else
            group.m_membership.AddFollower(peds[i]);
        group.m_membership.Process();
        group.m_intelligence.Process();
        void* wander = ext_TaskNew(0x48);
        // fcvtzs #3: trunc(frac16 * 8), direction 0..7.
        uint8 direction = static_cast<uint8>(static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 8.0f));
        ext_WanderGangCtor(wander, 4, direction, 5000, true,
                           ext_wanderTargetRadius);
        void* intelligence = at<void*>(ped, 0x538);
        ext_SetTask(static_cast<uint8*>(intelligence) + 0x8,
                    wander, 4, false);
        setBeInGroupTask(ped, groupId, false);
    }
    return true;
}

} // namespace

bool CPedGroupPlacer::PlaceGroup(ePedType type, int32 num,
                                 const CVector& pos,
                                 int32 mode) const {
    if (mode == 0 || mode == 1)
        return PlaceFormationGroup(type, num, pos, mode);
    if (mode == 2 || mode == 3)
        return PlaceChatGroup(type, num, pos, mode);
    if (mode == 5)
        return PlaceRandomGroup(type, num, pos, mode);
    return false;
}

bool CPedGroupPlacer::PlaceFormationGroup(ePedType type,
                                          int32 num,
                                          const CVector& pos,
                                          int32) const {
    int32 groupId = CPedGroups::AddGroup();
    if (groupId < 0)
        return false;
    CPedGroup& group = CPedGroups::ms_groups[groupId];

    if (visibleTooClose(pos))
        return false;
    if (!positionClear(pos, 3.0f))
        return false;
    float leaderZ;
    if (!spawnZ(pos, leaderZ))
        return false;
    int32 gang = static_cast<int32>(type) - 7;
    int32 model = ext_ChooseGangOccupation(gang);
    if (!modelLoaded(model))
        return false;
    CVector leaderSpawn(pos.x, pos.y, leaderZ);
    void* leader = ext_AddPed(type, static_cast<uint32>(model),
                              leaderSpawn, false);
    if (!leader)
        return false;

    CPed* peds[8];
    peds[0] = static_cast<CPed*>(leader);
    int32 count = 1;
    for (int32 i = 1; i < num; i++) {
        int32 followerModel = ext_ChooseGangOccupation(gang);
        if (!modelLoaded(followerModel))
            continue;
        void* ped = ext_AddPed(
            type, static_cast<uint32>(followerModel),
            leaderSpawn, false);
        if (!ped)
            continue;
        const CVector& leaderPos = pedPos(leader);
        CVector spawn(leaderPos.x + ext_msOffsets[i * 2],
                      leaderPos.y + ext_msOffsets[i * 2 + 1],
                      leaderPos.z);
        pedPos(ped) = spawn;
        bool hit = false;
        float ground = ext_FindGroundZFor3DCoord(
            spawn.x, spawn.y, spawn.z + 1.0f, &hit, nullptr);
        spawn.z = std::fmax(spawn.z, ground + 1.0f);
        if (!hit || std::fabs(spawn.z - leaderPos.z) > 1.0f ||
            !lineOfSightClear(spawn, leaderPos)) {
            ext_RemovePed(ped);
            continue;
        }
        pedPos(ped) = spawn;
        peds[count++] = static_cast<CPed*>(ped);
        ext_SetClumpAlpha(at<void*>(ped, 0x20), 0);
    }
    // count >= 1 always here; the original still checks.
    if (count < 1)
        return false;
    return finishGroup(group, groupId,
                       &ext_followAnyMeansAllocator, peds,
                       count);
}

bool CPedGroupPlacer::PlaceChatGroup(ePedType type, int32 num,
                                     const CVector& pos,
                                     int32) const {
    return placeCircleGroup(type, num, pos, false);
}

bool CPedGroupPlacer::PlaceRandomGroup(ePedType type, int32 num,
                                       const CVector& pos,
                                       int32) const {
    return placeCircleGroup(type, num, pos, true);
}
