// CTaskSimpleGoToPointFine — see TaskSimpleGoToPointFine.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x62B0E0..0x62B7A0 and 0x631140..0x6311BC (Clone/GetTaskType)
// of the locked target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI from
// Peds/Ped.h and Animation/AnimBlendAssociation.h where those
// classes are already reversed):
//   CPed: +0x08 position (when no matrix), +0x18 matrix ptr
//     (position at matrix+0x30), +0x20 clump, +0x538
//     intelligence*, +0x584 ped flag qword (bit 26 bIsDucking,
//     bit 32 bResetWalkAnims), +0x630 motion anim group,
//     +0x6A4 move-state-anim, +0x6C8 desired heading. Vtable
//     slot 24 is SetMoveAnim (Ped.h).
//   CAnimBlendAssociation: +0x30 blend amount, +0x34 blend
//     delta, +0x3C speed, +0x46 flags uint16 (bit 0 set here).
//     Vtable slot 1 is the deleting destructor, i.e. the
//     original `delete`s the association (TERAMATI).

#include "TaskSimpleGoToPointFine.h"

#include <cmath>
#include <cstddef>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

struct Vec2 {
    float x;
    float y;
};

// --- externals (asm labels, original mangled names) ------------
extern "C" {
bool ExtHasCircledTarget(void* self, void* ped)
    asm("_ZN15CTaskSimpleGoTo16HasCircledTargetEP4CPed");
void ExtSetUpIK(void* self, void* ped)
    asm("_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed");
void ExtQuitIK(void* self, void* ped)
    asm("_ZN15CTaskSimpleGoTo6QuitIKEP4CPed");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtGetTaskDuck(const void* intelligence, bool secondaryOnly)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
bool ExtControlDuckMove(void* duckTask, Vec2 move)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void* ExtAddAnimation(void* clump, int32 group, int32 anim)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump"
        "12AssocGroupId11AnimationId");

extern float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
} // extern "C"

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

using Self = CTaskSimpleGoToPointFine;

// Shared by MakeAbortable (after QuitIK), Finish and the
// finished path of ProcessPed (after QuitIK), TERAMATI
// identical sequences: still, refresh move anim, restore the
// task's move state, refresh again.
void StopPed(Self* self, CPed* ped) {
    ExtSetMoveState(ped, 1);
    VCall<void>(ped, 24); // CPed::SetMoveAnim
    ExtSetMoveState(ped, self->m_nMoveState);
    VCall<void>(ped, 24);
}

// delete anim (vtable slot 1, TERAMATI), null-safe at the
// call sites in the original.
void DeleteAnim(void* anim) {
    if (anim)
        VCall<void>(anim, 1);
}

void ConfigureAnim(void* anim, float blendAmount) {
    At<uint16>(anim, 0x46) |= uint16(1);
    At<float>(anim, 0x34) = 0.0f;
    At<float>(anim, 0x30) = blendAmount;
}

// AddAnimation result is dereferenced without a null check
// (quirk, TERAMATI): blend amount 0, speed 1.
void* EnsureAnim(void* clump, int32 group, int32 animId,
                 void* anim) {
    if (!anim) {
        anim = ExtAddAnimation(clump, group, animId);
        At<float>(anim, 0x30) = 0.0f;
        At<float>(anim, 0x3C) = 1.0f;
    }
    return anim;
}

} // namespace

Self::CTaskSimpleGoToPointFine(float moveRatio, CVector target,
                               float radius, CEntity* /*entity*/)
    : CTaskSimpleGoTo(4, target, radius),
      m_fMoveRatio(moveRatio) {}

Self::~CTaskSimpleGoToPointFine() = default;

CTask* Self::Clone() const {
    // The original inlines the base ctor with move state 4 and
    // copies only target/radius/ratio (quirk, TERAMATI).
    return new Self(m_fMoveRatio, m_vecTarget, m_fRadius,
                    nullptr);
}

int32 Self::GetTaskType() const { return 926; }

bool Self::MakeAbortable(CPed* ped, int32 /*priority*/,
                         const CEvent* /*event*/) {
    ExtQuitIK(this, ped);
    StopPed(this, ped);
    return true;
}

void Self::Finish(CPed* ped) { StopPed(this, ped); }

bool Self::ProcessPed(CPed* ped) {
    void* matrix = At<void*>(ped, 0x18);
    const CVector& pedPos =
        matrix ? At<CVector>(matrix, 0x30)
               : At<CVector>(ped, 0x08);
    const float dx = m_vecTarget.x - pedPos.x;
    const float dy = m_vecTarget.y - pedPos.y;
    // 2D distance only; z is ignored (TERAMATI).
    const float distSq = dy * dy + dx * dx + 0.0f;
    if (distSq <= m_fRadius * m_fRadius ||
        ExtHasCircledTarget(this, ped)) {
        ExtQuitIK(this, ped);
        StopPed(this, ped);
        return true;
    }
    SetBlendedMoveAnim(ped);
    At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(dx, dy, 0.0f, 0.0f));
    ExtSetUpIK(this, ped);
    return false;
}

void Self::SetBlendedMoveAnim(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    void* animIdle = ExtGetAssociation(clump, 3);
    void* animWalk = ExtGetAssociation(clump, 0);
    void* animRun = ExtGetAssociation(clump, 1);
    void* animSprint = ExtGetAssociation(clump, 2);
    void* anim10 = ExtGetAssociation(clump, 10);
    const int32 group = At<int32>(ped, 0x630);

    uint64& pedFlags = At<uint64>(ped, 0x584);
    if (pedFlags & (uint64(1) << 26)) { // bIsDucking
        void* intelligence = At<void*>(ped, 0x538);
        if (ExtGetTaskDuck(intelligence, false)) {
            const float duckRatio =
                std::fmin(m_fMoveRatio * 0.5f, 1.0f);
            // GetTaskDuck is called a second time and that
            // result is used unchecked (quirk, TERAMATI).
            ExtControlDuckMove(
                ExtGetTaskDuck(intelligence, false),
                Vec2{0.0f, -duckRatio});
            return;
        }
    }
    if (pedFlags & (uint64(1) << 32)) { // bResetWalkAnims
        if (animWalk)
            ExtSetCurrentTime(animWalk, 0.0f);
        if (animRun)
            ExtSetCurrentTime(animRun, 0.0f);
        if (animSprint)
            ExtSetCurrentTime(animSprint, 0.0f);
        pedFlags &= ~(uint64(1) << 32);
    }

    const float ratio = m_fMoveRatio;
    int32 moveState;
    if (ratio == 0.0f) {
        if (!animIdle)
            ExtBlendAnimation(clump, group, 3, 4.0f);
        DeleteAnim(animWalk);
        DeleteAnim(animRun);
        DeleteAnim(animSprint);
        ExtSetMoveState(ped, 1);
        m_nMoveState = 1;
        return; // +0x6A4 not written on this path (TERAMATI)
    }
    if (animIdle) {
        if (animWalk)
            ExtSetCurrentTime(animWalk, 0.0f);
        if (animRun)
            ExtSetCurrentTime(animRun, 0.0f);
        DeleteAnim(animIdle);
    }
    if (anim10) {
        At<float>(anim10, 0x34) = -1.0f;
        DeleteAnim(anim10);
    }
    if (ratio <= 1.0f) {
        // Negative ratios land here too, and the walk blend is
        // a fixed 1.0 regardless of ratio (quirks, TERAMATI).
        animWalk = EnsureAnim(clump, group, 0, animWalk);
        ConfigureAnim(animWalk, 1.0f);
        DeleteAnim(animRun);
        DeleteAnim(animSprint);
        moveState = 4;
    } else if (ratio <= 2.0f) {
        animWalk = EnsureAnim(clump, group, 0, animWalk);
        ConfigureAnim(animWalk, 2.0f - ratio);
        animRun = EnsureAnim(clump, group, 1, animRun);
        ConfigureAnim(animRun, ratio - 1.0f);
        DeleteAnim(animSprint);
        moveState = 6;
    } else if (ratio <= 3.0f) {
        // NaN also lands here: every comparison above is false
        // and ratio > 3 is false (quirk, TERAMATI).
        DeleteAnim(animWalk);
        animRun = EnsureAnim(clump, group, 1, animRun);
        ConfigureAnim(animRun, 3.0f - ratio);
        animSprint = EnsureAnim(clump, group, 2, animSprint);
        ConfigureAnim(animSprint, ratio - 2.0f);
        moveState = 7;
    } else {
        return; // ratio > 3: no move-state update (TERAMATI)
    }
    ExtSetMoveState(ped, moveState);
    At<int32>(ped, 0x6A4) = moveState;
    m_nMoveState = moveState;
}

float Self::BaseRatio(eMoveState moveState) {
    // Table at 0x7608B0 indexed by moveState-4 (TERAMATI).
    switch (static_cast<int32>(moveState)) {
    case 4: return 1.0f;
    case 5: return 0.0f;
    case 6: return 2.0f;
    case 7: return 3.0f;
    default: return 0.0f;
    }
}

void Self::SetTargetPos(CVector target) {
    if (m_vecTarget.x == target.x && m_vecTarget.y == target.y &&
        m_vecTarget.z == target.z &&
        m_fRadius == goToTargetRadius)
        return;
    m_vecTarget = target;
    m_fRadius = goToTargetRadius;
    m_nFlags = static_cast<uint8>((m_nFlags & 0xD0) | 0x20);
}

void Self::SetMoveRatio(float moveRatio) {
    m_fMoveRatio = moveRatio;
}
