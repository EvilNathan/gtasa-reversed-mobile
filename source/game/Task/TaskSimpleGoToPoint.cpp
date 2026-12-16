// CTaskSimpleGoToPoint — see TaskSimpleGoToPoint.h. Bodies
// reimplemented from the arm64 disassembly at 0x6316D4 (dtor),
// 0x6319C4..0x631B4C (ctor/D0/MakeAbortable), 0x631B4C..
// 0x63202C (ProcessPed) and 0x63ED40..0x63EDF0 (Clone/
// GetTaskType, inline in the header) of the locked target
// build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI):
//   CPed: +0x08 position (when no matrix), +0x18 matrix ptr
//     (position at matrix+0x30), +0x68 velocity xy, +0xEA
//     surface byte, +0x538 intelligence* (event scanner at
//     intelligence+0x2D0), +0x540 ptr (byte +0xA0), +0x550
//     int32, +0x584 flag qwords (second qword bits 3/7/38
//     read here), +0x590 byte (bit 6 skips the z circled
//     check), +0x630 anim group, +0x698 int32 (bit 3 set
//     here), +0x6C8 desired heading, +0x730 weapon type array
//     (stride 0x20, index int8 at +0x8DC). Vtable slot 24 is
//     SetMoveAnim.
//   CPad: +0x110 uint16. CWeaponInfo: +0x19 byte (bit 1).
//   CAnimBlendAssociation: +0x18 ptr compared between the
//     walk/run animations of the ped's anim group.

#include "TaskSimpleGoToPoint.h"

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
void ExtSetUpIK(void* self, void* ped)
    asm("_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed");
bool ExtIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void ExtStandStillCtor(void* self, int32 duration, bool forever,
                       bool tillStopped, float delta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
bool ExtStandStillProcess(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void ExtScanForEventsNow(void* scanner, void* ped, int32 type)
    asm("_ZN13CEventScanner16ScanForEventsNowERK4CPedi");
void* ExtGetTaskDuck(const void* intelligence, bool secondaryOnly)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
bool ExtControlDuckMove(void* duckTask, Vec2 move)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPad(int32 index) asm("_ZN4CPad6GetPadEi");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* ExtGetTaskHold(const void* intelligence, bool secondaryOnly)
    asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
bool ExtCantSprintOn(void* surfaceInfos, uint32 surface)
    asm("_ZN14SurfaceInfos_c12CantSprintOnEj");
void ExtSetPlayerMoveBlendRatio(void* ped, void* target)
    asm("_ZN10CPlayerPed23SetPlayerMoveBlendRatioEP7CVector");
void ExtSetRealMoveAnim(void* ped)
    asm("_ZN10CPlayerPed15SetRealMoveAnimEv");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void* ExtGetAnimation(void* group, uint32 animId)
    asm("_ZN20CAnimBlendAssocGroup12GetAnimationEj");
float ExtControlButtonSprint(void* ped, int32 type)
    asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");

extern char g_ikChainMan[] asm("g_ikChainMan");
extern char g_surfaceInfos[] asm("g_surfaceInfos");
extern float ms_fTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern char ms_aAnimAssocGroups[]
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
} // extern "C"

using Self = CTaskSimpleGoToPoint;

// Inline QuitIK (TERAMATI identical at every site): only when
// the IK flag bit is set, and the bit is NOT cleared (quirk).
void QuitIKInline(Self* self, CPed* ped) {
    if (self->m_nFlags & 0x10) {
        if (ExtIsLooking(g_ikChainMan, ped))
            ExtAbortLookAt(g_ikChainMan, ped, 250);
    }
}

// Shared tail of the event-scan and heading paths: drop the
// IK look if flag bit 5 was set, (re)set up IK, clear flag2
// bit 4, keep going (return false).
bool SetUpIKTail(Self* self, CPed* ped) {
    if (self->m_nFlags & 0x20) {
        QuitIKInline(self, ped);
        self->m_nFlags =
            static_cast<uint8>(self->m_nFlags & ~0x20);
    }
    ExtSetUpIK(self, ped);
    self->Flags2() = static_cast<uint8>(self->Flags2() & ~0x10);
    return false;
}

const CVector& PedPos(CPed* ped) {
    void* matrix = At<void*>(ped, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(ped, 0x08);
}

} // namespace

Self::CTaskSimpleGoToPoint(int32 moveState,
                           const CVector& target, float radius,
                           bool flag0, bool mustOvershoot)
    : CTaskSimpleGoTo(moveState, target, radius) {
    // Upper bits of the fresh allocation survive (quirk,
    // TERAMATI); m_aPrevPos is left untouched.
    Flags2() = static_cast<uint8>((Flags2() & 0xE0) |
                                  (flag0 ? 0x01 : 0) |
                                  (mustOvershoot ? 0x08 : 0));
}

Self::~CTaskSimpleGoToPoint() = default;

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* /*event*/) {
    QuitIKInline(this, ped);
    if (static_cast<uint32>(priority - 1) <= 1) {
        if (priority == 2) {
            alignas(8) char standStill[0x28];
            ExtStandStillCtor(standStill, 0, false, false, 8.0f);
            ExtStandStillProcess(standStill, ped);
            ExtStandStillDtor(standStill);
        }
        return true;
    }
    Flags2() = static_cast<uint8>(Flags2() | 0x02);
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    At<int32>(ped, 0x698) |= 0x08;

    // Inline HasCircledTarget with a finished latch (the base
    // function itself is not called here, TERAMATI).
    {
        const CVector& pos = PedPos(ped);
        bool circled = false;
        if (!(At<uint8>(ped, 0x590) & 0x40) &&
            std::fabs(pos.z - m_vecTarget.z) >= 2.0f) {
            circled = false;
        } else {
            // Branch shape kept: NaN sets the low bit of each
            // pair (quirk, TERAMATI).
            if (!(pos.x >= m_vecTarget.x))
                m_nFlags = static_cast<uint8>(m_nFlags | 0x01);
            else if (!(pos.x <= m_vecTarget.x))
                m_nFlags = static_cast<uint8>(m_nFlags | 0x02);
            if (!(pos.y >= m_vecTarget.y))
                m_nFlags = static_cast<uint8>(m_nFlags | 0x04);
            else if (!(pos.y <= m_vecTarget.y))
                m_nFlags = static_cast<uint8>(m_nFlags | 0x08);
            circled = (~m_nFlags & 0x0F) == 0;
        }
        if (circled && !(Flags2() & 0x10)) {
            Flags2() = static_cast<uint8>(Flags2() | 0x04);
            QuitIKInline(this, ped);
            return true;
        }
    }

    // Event scan bits in the second ped flag qword: scan,
    // clear only the bit that fired (bit 3 wins over bit 7),
    // then restart IK and keep going. The first qword is
    // rewritten unchanged in the original (quirk, TERAMATI).
    {
        uint64& flagsHi = At<uint64>(ped, 0x58C);
        if (flagsHi & (uint64(1) << 3)) {
            ExtScanForEventsNow(
                static_cast<char*>(At<void*>(ped, 0x538)) + 0x2D0,
                ped, 0);
            flagsHi &= ~(uint64(1) << 3);
            return SetUpIKTail(this, ped);
        }
        if (flagsHi & (uint64(1) << 7)) {
            ExtScanForEventsNow(
                static_cast<char*>(At<void*>(ped, 0x538)) + 0x2D0,
                ped, 1);
            flagsHi &= ~(uint64(1) << 7);
            return SetUpIKTail(this, ped);
        }
    }

    const CVector& pos = PedPos(ped);
    const float dx = m_vecTarget.x - pos.x;
    const float dy = m_vecTarget.y - pos.y;
    const float distSq = dx * dx + dy * dy;
    const float posZ = pos.z;
    const float targetZ = m_vecTarget.z;
    float dirX, dirY = dy; // dirY kept raw when distSq <= 0
    if (!(distSq <= 0.0f)) { // NaN takes the sqrt path
        const float inv = 1.0f / std::sqrt(distSq);
        dirX = dx * inv;
        dirY = dy * inv;
    } else {
        dirX = 1.0f; // quirk: dir is (1, dy), TERAMATI
    }

    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetTaskDuck(intelligence, false)) {
        // GetTaskDuck is called a second time and that result
        // is used unchecked (quirk, TERAMATI). The duck ratio
        // constant -1.1f is read from .rodata 0x73DA44.
        ExtControlDuckMove(
            ExtGetTaskDuck(intelligence, false),
            Vec2{0.0f, m_nMoveState == 4 ? -0.75f : -1.1f});
    } else {
        ExtSetMoveState(ped, m_nMoveState);
        if (ExtIsPlayer(ped)) {
            void* pad = ExtGetPad(0);
            if (At<uint16>(pad, 0x110) != 0) {
                ExtSetPlayerMoveBlendRatio(ped, nullptr);
                ExtSetRealMoveAnim(ped);
            } else {
                bool sprinted = false;
                const int8 weaponIndex = At<int8>(ped, 0x8DC);
                void* weaponInfo = ExtGetWeaponInfo(
                    At<int32>(ped, 0x730 + weaponIndex * 0x20), 1);
                bool blocked =
                    (At<uint8>(weaponInfo, 0x19) & 0x02) != 0;
                if (!blocked && ExtGetTaskHold(intelligence, false)) {
                    // Second call, result dereferenced unchecked
                    // (quirk, TERAMATI).
                    blocked =
                        At<void*>(ExtGetTaskHold(intelligence, false),
                                  0x50) != nullptr;
                }
                if (!blocked)
                    blocked = At<uint8>(At<void*>(ped, 0x540),
                                        0xA0) != 0;
                if (!blocked) {
                    const int32 group = At<int32>(ped, 0x630);
                    if (!ExtCantSprintOn(
                            g_surfaceInfos,
                            At<uint8>(ped, 0xEA))) {
                        char* animGroup =
                            ms_aAnimAssocGroups + group * 0x20;
                        void* anim1 = ExtGetAnimation(animGroup, 1);
                        void* ptr1 = At<void*>(anim1, 0x18);
                        void* anim2 = ExtGetAnimation(animGroup, 2);
                        if (ptr1 != At<void*>(anim2, 0x18) &&
                            ExtControlButtonSprint(ped, 0) >= 1.0f) {
                            ExtSetMoveState(ped, 7);
                            sprinted = true;
                        }
                    }
                }
                if (!sprinted && At<int32>(ped, 0x550) == 7)
                    ExtSetMoveState(ped, 6);
                ExtSetPlayerMoveBlendRatio(
                    ped, (Flags2() & 0x01) ? &m_vecTarget
                                           : nullptr);
                ExtSetRealMoveAnim(ped);
            }
        } else {
            // CPed::SetMoveAnim, vtable slot 24.
            void* const* vtable = At<void* const*>(ped, 0);
            reinterpret_cast<void (*)(void*)>(vtable[24])(ped);
        }
    }

    // Arrival check. The previous position is stored before
    // the checks, so it updates even on the finishing call.
    const float prevX = m_aPrevPos[0];
    const float prevY = m_aPrevPos[1];
    m_aPrevPos[2] = pos.z;
    m_aPrevPos[0] = pos.x;
    m_aPrevPos[1] = pos.y;
    const uint8 flags2 = Flags2();

    bool finish = false;
    if (!(distSq >= m_fRadius * m_fRadius) &&
        !(flags2 & 0x10) &&
        (std::fabs(posZ - targetZ) < 2.0f ||
         (At<uint64>(ped, 0x58C) & (uint64(1) << 38)) != 0)) {
        const float dot = dx * (m_vecTarget.x - prevX) +
                          dy * (m_vecTarget.y - prevY);
        finish = dot < 0.0f || !(flags2 & 0x08);
    }
    if (!finish && !(flags2 & 0x08) && !(flags2 & 0x10)) {
        // Predicted position after one time step must still be
        // short of the target along the approach direction.
        const float predX = pos.x + At<float>(ped, 0x68) *
                                        ms_fTimeStep;
        const float predY = pos.y + At<float>(ped, 0x6C) *
                                        ms_fTimeStep;
        const float dot = dx * (m_vecTarget.x - predX) +
                          dy * (m_vecTarget.y - predY);
        finish = !(dot > 0.0f);
    }
    if (finish) {
        // Stored from the snapshot, not re-read (TERAMATI).
        Flags2() = static_cast<uint8>(flags2 | 0x04);
        QuitIKInline(this, ped);
        return true;
    }

    if (flags2 & 0x02) {
        // Abort pending: finish without setting the heading.
        QuitIKInline(this, ped);
        return true;
    }
    At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(dirX, dirY, 0.0f, 0.0f));
    return SetUpIKTail(this, ped);
}
