#include "TaskComplexWanderGang.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position
// at matrix+0x30); field names BELUM TERBUKTI. Node positions
// come from ThePaths.pNodes[region] (CPathFind+0x1008) indexed
// by the node index at stride 0x28 (CPathNode), int16 coors at
// +0x10 scaled by 0.125. The original ctor/Clone inline the
// CTaskComplexWander ctor (calling CTaskComplex::CTaskComplex
// directly); delegating to the reversed Wander ctor here is
// the same stores.

namespace {

extern "C" {
extern uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

CTaskComplexWanderGangTail& Tail(CTaskComplexWanderGang* self) {
    return *reinterpret_cast<CTaskComplexWanderGangTail*>(self);
}
const CTaskComplexWanderGangTail& Tail(
    const CTaskComplexWanderGang* self) {
    return *reinterpret_cast<const CTaskComplexWanderGangTail*>(
        self);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// 999999 (literal at 0x744794) when the region is 0xFFFF or
// the region has no node array; the index is not checked
// (quirk, TERAMATI).
float DistSqToNode(CNodeAddress node, const CPed* ped) {
    if (node.Region == 0xFFFF)
        return 999999.0f;
    const CPathNode* nodes = ThePaths.pNodes[node.Region];
    if (!nodes)
        return 999999.0f;
    const CPathNode& pathNode = nodes[node.Index];
    const CVector& pedPos = EntityPos(ped);
    const float dx = pedPos.x - pathNode.CoorsX * 0.125f;
    const float dy = pedPos.y - pathNode.CoorsY * 0.125f;
    const float dz = pedPos.z - pathNode.CoorsZ * 0.125f;
    return dx * dx + dy * dy + dz * dz;
}

} // namespace

CTaskComplexWanderGang::CTaskComplexWanderGang(
    int32 moveState, uint8 dir, int32 minWanderTime,
    bool sensibly, float targetRadius)
    : CTaskComplexWander(moveState, dir, sensibly,
                         targetRadius) {
    auto& tail = Tail(this);
    tail.m_minWanderTime = minWanderTime;
    // Inlined CTaskTimer start: the original zeroes the timer
    // first, then stores now/duration and sets active; the
    // pad bytes at 0x3E..0x3F stay untouched (quirk).
    tail.m_timer.m_iStartTime = static_cast<int32>(timerNow);
    tail.m_timer.m_iDuration = minWanderTime;
    tail.m_timer.m_bIsActive = 1;
    tail.m_timer.m_bIsStopped = 0;
}

CTaskComplexWanderGang::~CTaskComplexWanderGang() = default;

CTask* CTaskComplexWanderGang::Clone() const {
    // Radius back to the 0.5 literal, nodes not copied, timer
    // restarted by the ctor (quirks, TERAMATI).
    return new CTaskComplexWanderGang(
        m_iMoveState, m_iDir, Tail(this).m_minWanderTime,
        m_bWanderSensibly != 0, 0.5f);
}

int32 CTaskComplexWanderGang::GetWanderType() const {
    return WANDER_TYPE_GANG;
}

void CTaskComplexWanderGang::ScanForStuff(CPed* /*ped*/) {}

uint8 CTaskComplexWanderGang::CanJoinGang() {
    CTaskTimer& timer = Tail(this).m_timer;
    if (!timer.m_bIsActive)
        return 0;
    const uint32 now = timerNow;
    int32 start = timer.m_iStartTime;
    if (timer.m_bIsStopped) {
        // Resumed in place: start reset to now, so the check
        // below runs against the full duration again (quirk).
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = static_cast<int32>(now);
        start = static_cast<int32>(now);
    }
    // Unsigned comparison (cset ls, TERAMATI).
    return static_cast<uint32>(start + timer.m_iDuration) <= now
        ? 1
        : 0;
}

float CTaskComplexWanderGang::GetDistanceSqToNode(CPed* ped) {
    // Next node first, then last; fminnm in the original.
    const float next = DistSqToNode(m_NextNode, ped);
    const float last = DistSqToNode(m_LastNode, ped);
    return std::fmin(last, next);
}
