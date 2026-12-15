#include "TaskComplexReactToAttack.h"

#include <cmath>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// inflictor+0x5A byte, type bits & 7 (name BELUM TERBUKTI);
// entity+0x18 matrix ptr, position at matrix+0x30 or, with no
// matrix, at entity+0x08 (x/y only read here); ped+0x58B byte
// bit2, ped+0x584 qword bit1 cleared before knockback,
// ped+0x6AC float < 30 (health INFERENSI); pad+0x110 uint16
// and pad uint16s at +0x00/+0x02/+0x10/+0x12/+0x14/+0x16
// (names BELUM TERBUKTI). CTaskSimpleBeHit inline fields
// (DWARF TaskAttack.h:682, size 0x38): m_pAttacker +0x10,
// m_bIsFinished/m_bAnimAdded +0x18/+0x19 (one strh 0),
// m_nAnimId +0x1C = 191 and m_nAnimGroup +0x20 = 0 (one
// 8-byte store of 0xBF at +0x1C), m_eHitZone +0x24,
// m_nHitPower +0x28 = (int32)m_fDamage, m_nDirn +0x2C,
// m_pAnim +0x30 = nullptr.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtFallAndGetUpCtor(void* self, int32 anim, int32 group,
                         int32 downTime)
    asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId"
        "12AssocGroupIdi");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
bool ExtGetTarget(void* pad, bool arg)
    asm("_ZN4CPad9GetTargetEb");
// CVector by value: three floats in s0-s2 (TERAMATI).
void ExtApplyMoveForce(void* physical, float x, float y, float z)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");

// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
extern char vtBeHit[] asm("_ZTV16CTaskSimpleBeHit")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

CTask* MakeNone() {
    void* mem = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(mem);
    At<void*>(mem, 0) = vtNone + 0x10;
    return static_cast<CTask*>(mem);
}

CTask* MakeFall(int32 pedHitDir) {
    void* mem = ExtTaskNew(0x28);
    ExtFallAndGetUpCtor(mem, pedHitDir == 2 ? 26 : 20, 0, 1000);
    return static_cast<CTask*>(mem);
}

} // namespace

CTaskComplexReactToAttack::CTaskComplexReactToAttack(
    eWeaponType weaponUsed, CEntity* inflictor, float damage,
    int32 pedHitDir, ePedPieceTypes hitZone)
    : m_bNewTarget(false),
      m_bHasAborted(false),
      m_eWeaponUsed(weaponUsed),
      m_pInflictor(inflictor),
      m_fDamage(damage),
      m_iPedHitDir(pedHitDir),
      m_eHitZone(hitZone) {
    if (m_pInflictor)
        ExtRegisterReference(
            m_pInflictor, reinterpret_cast<void**>(&m_pInflictor));
}

CTaskComplexReactToAttack::~CTaskComplexReactToAttack() {
    if (m_pInflictor)
        ExtCleanUpOldReference(
            m_pInflictor, reinterpret_cast<void**>(&m_pInflictor));
}

CTask* CTaskComplexReactToAttack::Clone() const {
    // Flags reset by the ctor, not copied (TERAMATI).
    return new CTaskComplexReactToAttack(m_eWeaponUsed,
                                         m_pInflictor, m_fDamage,
                                         m_iPedHitDir, m_eHitZone);
}

int32 CTaskComplexReactToAttack::GetTaskType() const {
    return 1006;
}

bool CTaskComplexReactToAttack::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (m_bHasAborted)
        return true;
    // Unsigned (priority - 1) <= 1, i.e. priorities 1 and 2.
    if (static_cast<uint32>(priority - 1) > 1)
        return false;
    // No null check on m_pSubTask in the original (TERAMATI).
    m_bHasAborted = m_pSubTask->MakeAbortable(ped, priority, event);
    return m_bHasAborted;
}

CTask* CTaskComplexReactToAttack::CreateNextSubTask(
    CPed* /*ped*/) {
    if (m_bHasAborted)
        return nullptr;
    // Result discarded in the original (quirk, TERAMATI).
    (void)m_pSubTask->GetTaskType();
    return nullptr;
}

CTask* CTaskComplexReactToAttack::CreateSubTask(int32 type) {
    switch (type) {
    case 200:
        return MakeNone();
    case 208:
        return MakeFall(m_iPedHitDir);
    case 1008: {
        void* attacker = nullptr;
        if (m_pInflictor &&
            (At<uint8>(m_pInflictor, 0x5A) & 7) == 3)
            attacker = m_pInflictor;
        void* mem = ExtTaskNew(0x38);
        ExtTaskSimpleCtor(mem);
        At<void*>(mem, 0) = vtBeHit + 0x10;
        At<void*>(mem, 0x10) = attacker;
        At<uint16>(mem, 0x18) = 0;
        At<uint64>(mem, 0x1C) = 0xBF;
        At<int32>(mem, 0x24) = m_eHitZone;
        At<int32>(mem, 0x28) = static_cast<int32>(m_fDamage);
        At<int32>(mem, 0x2C) = m_iPedHitDir;
        At<void*>(mem, 0x30) = nullptr;
        if (attacker)
            ExtRegisterReference(attacker, &At<void*>(mem, 0x10));
        return static_cast<CTask*>(mem);
    }
    default:
        return nullptr;
    }
}

CTask* CTaskComplexReactToAttack::CreateFirstSubTask(CPed* ped) {
    m_bNewTarget = false;
    if (ExtIsPlayer(ped) && m_eWeaponUsed >= 10) {
        void* pad = ExtGetPad(0);
        if (At<uint16>(pad, 0x110) == 0 &&
            (ExtGetTarget(pad, false) ||
             At<uint16>(pad, 0x00) != 0 ||
             At<uint16>(pad, 0x02) != 0 ||
             At<uint16>(pad, 0x10) != 0 ||
             At<uint16>(pad, 0x12) != 0 ||
             At<uint16>(pad, 0x14) != 0 ||
             At<uint16>(pad, 0x16) != 0))
            return MakeNone();
    }
    if (m_eHitZone != 3)
        return CreateSubTask(1008);
    if (At<uint8>(ped, 0x58B) & 4) {
        if (m_eWeaponUsed == 27 || m_eWeaponUsed == 25 ||
            (m_eWeaponUsed == 24 && !ExtIsPlayer(ped))) {
            // Knockback away from the inflictor; no null check
            // on m_pInflictor in the original (TERAMATI).
            const void* inflictor = m_pInflictor;
            const void* infMatrix = At<const void*>(inflictor, 0x18);
            const uint8* infPos =
                infMatrix
                    ? static_cast<const uint8*>(infMatrix) + 0x30
                    : static_cast<const uint8*>(inflictor) + 0x08;
            const void* pedMatrix = At<const void*>(ped, 0x18);
            const uint8* pedPos =
                pedMatrix
                    ? static_cast<const uint8*>(pedMatrix) + 0x30
                    : static_cast<const uint8*>(
                          static_cast<const void*>(ped)) +
                          0x08;
            const float dx = At<float>(infPos, 0) -
                             At<float>(pedPos, 0);
            const float dy = At<float>(infPos, 4) -
                             At<float>(pedPos, 4);
            const float dist2 = dx * dx + dy * dy;
            float fx, fy;
            if (dist2 > 0.0f) {
                const float inv = 1.0f / std::sqrt(dist2);
                fx = dx * inv * -5.0f;
                fy = dy * inv * -5.0f;
            } else {
                // Quirk: fx fixed, fy from unnormalised dy.
                fx = -5.0f;
                fy = dy * -5.0f;
            }
            At<uint64>(ped, 0x584) &= ~uint64(2);
            ExtApplyMoveForce(ped, fx, fy, 5.0f);
            return MakeFall(m_iPedHitDir);
        }
    }
    if (m_eWeaponUsed > 8)
        return CreateSubTask(1008);
    if (At<float>(ped, 0x6AC) < 30.0f)
        return MakeFall(m_iPedHitDir);
    return CreateSubTask(1008);
}

CTask* CTaskComplexReactToAttack::ControlSubTask(CPed* ped) {
    if (m_bNewTarget)
        return CreateFirstSubTask(ped); // virtual, slot 11
    // Result discarded in the original (quirk, TERAMATI).
    (void)m_pSubTask->GetTaskType();
    return m_pSubTask;
}
