// CTaskSimpleGoTo — see TaskSimpleGoTo.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x631664..0x6319C4 of the locked target build. Reversed,
// NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI from
// Core/Entity.h, Core/Pad.h, Peds/Ped.h where those classes
// are already reversed):
//   CPed/CEntity: +0x08 position (when no matrix), +0x18
//     matrix ptr (forward vector at matrix+0x10, position at
//     matrix+0x30), +0x538 intelligence* (task manager at
//     intelligence+0x08), +0x590 flag byte (bit 6 skips the
//     HasCircledTarget z check; name BELUM TERBUKTI).
//   CPad: +0x110 uint16 DisablePlayerControls.

#include "TaskSimpleGoTo.h"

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

// --- externals (asm labels, original mangled names) ------------
// bool8 parameters/returns mangle as `h`, bool as `b`
// (TERAMATI from the relocations): LookAt's keepHeadStill and
// force are bool8. GetIsOnScreen/IsLooking return bool/bool8
// in their headers, but the original tests only bit 0 / masks
// with 0xFF, so they are declared uint8 here to keep that
// exact test shape (quirk, TERAMATI).
extern "C" {
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
uint8 ExtGetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
void* ExtGetLookAtEntity(void* ik, void* ped)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void ExtLookAt(void* ik, const char* name, void* ped,
               void* entity, int32 duration, int32 boneTag,
               CVector* offset, uint8 keepHeadStill, float speed,
               int32 blendTime, int32 priority, uint8 force)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityii"
        "P5RwV3dhfiih");
uint8 ExtIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* ik, void* ped, int32 blendTime)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");

extern char g_ikChainMan[] asm("g_ikChainMan"); // 0xC98340
// File-static in the original TU (address 0xC9EC70, in BSS);
// the name is INFERENSI from the identical accesses in
// TaskComplexAvoidEntity/TaskComplexAvoidOtherPedWhile-
// Wandering. An extern to a _ZL (internal-linkage) symbol can
// never bind to the original TU, so the storage is defined
// here under that label; value bits 0x3f6c835e TERAMATI from
// the global-ctor initialiser (L05GlobalCtors).
float pedIkDiffDot asm("_ZL14g_PedIkDiffDot") = 0.9238795f;
} // extern "C"

const CVector& PedPos(const CPed* ped) {
    const void* matrix = At<void*>(ped, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(ped, 0x08);
}

using Self = CTaskSimpleGoTo;

} // namespace

// 0x760A10, value 0.5f (TERAMATI from .rodata).
float Self::ms_fTargetRadius = 0.5f;

// 0x631664 (C2 only; no C1 in the locked build). The base
// CTaskSimple ctor runs first; only the top two bits of the
// fresh m_nFlags byte survive, the rest of the allocation
// (0x25..0x27) is untouched (quirks, TERAMATI).
Self::CTaskSimpleGoTo(int32 moveState, const CVector& target,
                      float radius)
    : m_nMoveState(moveState),
      m_vecTarget(target),
      m_fRadius(radius) {
    m_nFlags = static_cast<uint8>(m_nFlags & 0xC0);
}

// D1/D2 0x6316D4: a bare tail-branch to CTaskSimple::~
// CTaskSimple (shared with CTaskSimpleGoToPoint's D2); the
// vptr is not reset in the original. D0 0x6316D8 is a
// `brk #1` trap (abstract class). The defaulted destructor
// here is the closest expressible form against the
// TaskAttack.h definition (see header conflict note).
Self::~CTaskSimpleGoTo() = default;

// 0x6316DC. Accumulates quadrant bits into m_nFlags low
// nibble (bit 0/1: ped x below/above target x, bit 2/3:
// ped y below/above target y) and reports whether all four
// have been seen. Branch shape kept: NaN comparisons set the
// low bit of each pair, exact equality sets neither, and a
// NaN z difference does not block (quirks, TERAMATI).
bool Self::HasCircledTarget(CPed* ped) {
    const CVector& pos = PedPos(ped);
    if (!(At<uint8>(ped, 0x590) & 0x40) &&
        std::fabs(pos.z - m_vecTarget.z) >= 2.0f)
        return false;
    if (!(pos.x >= m_vecTarget.x))
        m_nFlags = static_cast<uint8>(m_nFlags | 0x01);
    else if (!(pos.x <= m_vecTarget.x))
        m_nFlags = static_cast<uint8>(m_nFlags | 0x02);
    if (!(pos.y >= m_vecTarget.y))
        m_nFlags = static_cast<uint8>(m_nFlags | 0x04);
    else if (!(pos.y <= m_vecTarget.y))
        m_nFlags = static_cast<uint8>(m_nFlags | 0x08);
    return (~m_nFlags & 0x0F) == 0;
}

// 0x631794. Starts a head look-at toward a point past the
// target when the ped is on screen, not already looking,
// has no secondary IK task, is not the player with controls
// enabled, the parent task is not type 917/939, the target
// is more than 3 units away and not already roughly in
// front (dot with matrix forward below g_PedIkDiffDot).
// Call/check order is exactly as read (TERAMATI); in
// particular CPad::GetPad(0) runs before every early return,
// FindPlayerPed only after the secondary-task check, and
// GetTaskType is called twice when the first answer is not
// 917 (quirk). A NaN distance returns, a NaN dot proceeds
// (branch shapes kept, TERAMATI). The matrix is dereferenced
// for the forward vector without a null check (quirk).
void Self::SetUpIK(CPed* ped) {
    void* pad = ExtGetPad(0);
    if (!(ExtGetIsOnScreen(ped) & 1))
        return;
    if (m_nFlags & 0x10)
        return;
    if (ExtGetLookAtEntity(g_ikChainMan, ped))
        return;
    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetTaskSecondary(
            static_cast<char*>(intelligence) + 0x8, 5))
        return;
    if (ExtFindPlayerPed(-1) == ped &&
        At<uint16>(pad, 0x110) == 0)
        return;
    if (m_pParent) {
        if (m_pParent->GetTaskType() == 917)
            return;
        if (m_pParent->GetTaskType() == 939)
            return;
    }
    const CVector& pos = PedPos(ped);
    CVector dir(m_vecTarget.x - pos.x, m_vecTarget.y - pos.y,
                m_vecTarget.z - pos.z);
    // fmadd order in the original: dx*dx + dy*dy, then dz*dz.
    const float distSq =
        dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y);
    if (!(distSq > 9.0f))
        return;
    dir.Normalise();
    const CVector& forward =
        At<CVector>(At<void*>(ped, 0x18), 0x10);
    const float dot = dir.z * forward.z +
                      (dir.x * forward.x + dir.y * forward.y);
    if (dot >= pedIkDiffDot)
        return;
    // Name string "TaskGoTo" at 0x760AD0, z lift 0.61f at
    // 0x760968 (TERAMATI). x/y anchor on the target, z on
    // the ped position (quirk, TERAMATI).
    CVector lookPos(m_vecTarget.x + dir.x * 2.0f,
                    m_vecTarget.y + dir.y * 2.0f,
                    pos.z + dir.z * 2.0f + 0.61f);
    ExtLookAt(g_ikChainMan, "TaskGoTo", ped, nullptr, 5000, -1,
              &lookPos, 0, 0.25f, 500, 3, 0);
    m_nFlags = static_cast<uint8>(m_nFlags | 0x10);
}

// 0x63196C. Blends the look-at out over 250 ms, but only
// when the IK latch is set and the ped is still looking;
// the latch bit is NOT cleared (quirk, TERAMATI), so a later
// SetUpIK on this task early-returns.
void Self::QuitIK(CPed* ped) {
    if (!(m_nFlags & 0x10))
        return;
    if (!(ExtIsLooking(g_ikChainMan, ped) & 0xFF))
        return;
    ExtAbortLookAt(g_ikChainMan, ped, 250);
}
