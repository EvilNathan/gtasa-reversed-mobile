#include "TaskSimpleThrowProjectile.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// CPed: +0x20 clump, +0x540 player data (its +0x38 float is
// the throw charge, name INFERENSI), +0x5C8 pointer whose
// +0x18 int32 is the bone id fed to RpHAnimIDGetIndex (name
// INFERENSI), weapons at +0x730 + int8(+0x8DC)*0x20 with the
// weapon type int32 at +0x00. CEntity: +0x08 position,
// +0x18 matrix pointer (position at matrix+0x30).
// CWeaponInfo: +0x19 flag byte (bit0 gates ProcessPed),
// +0x1C anim group int32, +0x24 CVector fire offset (name
// INFERENSI), +0x48/+0x54 float fire thresholds for anim
// 229/230 (names INFERENSI). CAnimBlendAssociation: +0x34
// float blend delta (name INFERENSI), +0x38 float current
// time, +0x40 float frame step (name INFERENSI), +0x44
// int16 anim id, +0x46 flag byte (bit0 gates firing).
// CEvent: vtable slot 2 returns the type (name INFERENSI);
// bytes +0x0D/+0x2D (bit1)/+0x48 gate the abort, names
// BELUM TERBUKTI.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
using AnimCallback = void (*)(void* anim, void* data);
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
// int32 + bit0 test, as in the original (tbz), not bool.
int32 ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtBlendAnimation(void* clump, int32 group, int32 animId,
                        float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetAnimHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 ExtRpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
void* ExtRpHAnimHierarchyGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void ExtRwV3dTransformPoints(CVector* out, const CVector* in,
                             int32 count, const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void ExtWeaponFire(void* weapon, void* entity, CVector* origin,
                   CVector* target, void* targetEntity,
                   CVector* targetPos, void* arg)
    asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");

extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

void* PedWeapon(CPed* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return static_cast<uint8*>(static_cast<void*>(ped)) + 0x730 +
           slot * 0x20;
}
int32 PedWeaponType(CPed* ped) {
    return At<int32>(PedWeapon(ped), 0x0);
}
CVector EntityPos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        return At<CVector>(matrix, 0x30);
    return At<CVector>(entity, 0x8);
}
float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}
bool IsZero(const CVector& v) {
    return v.x == 0.0f && v.y == 0.0f && v.z == 0.0f;
}

constexpr int32 kAnimStart = 228; // 0xE4
constexpr int32 kAnimThrow = 229; // 0xE5
constexpr int32 kAnimThrowFar = 230; // 0xE6

} // namespace

using Self = CTaskSimpleThrowProjectile;

Self::CTaskSimpleThrowProjectile(CEntity* target,
                                 CVector targetPos)
    : m_bIsFinished(false), m_bStartThrowFinished(false),
      m_bButtonReleased(false), m_pAnim(nullptr),
      m_pTargetEntity(target), m_vecTargetPos(targetPos) {
    if (m_pTargetEntity)
        ExtRegisterReference(m_pTargetEntity,
                             reinterpret_cast<void**>(
                                 &m_pTargetEntity));
    m_nButtonCounter = static_cast<int32>(timerMs);
}

Self::~CTaskSimpleThrowProjectile() {
    if (m_pAnim) {
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    if (m_pTargetEntity)
        ExtCleanUpOldReference(m_pTargetEntity,
                               reinterpret_cast<void**>(
                                   &m_pTargetEntity));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetEntity, m_vecTargetPos);
}

int32 Self::GetTaskType() const { return 1018; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* event) {
    if (priority == 2) {
        if (m_pAnim) {
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            At<float>(m_pAnim, 0x34) = -1000.0f;
            m_pAnim = nullptr;
        }
        // m_bIsFinished deliberately not set (quirk).
        return true;
    }
    if (event) {
        using GetType = int32 (*)(const void*);
        const auto getType =
            reinterpret_cast<GetType*>(*reinterpret_cast<void* const*>(
                event))[2];
        if (getType(event) == 9 &&
            ((At<uint8>(event, 0x48) && At<uint8>(event, 0xD)) ||
             (At<uint8>(event, 0x2D) & 2))) {
            if (m_pAnim) {
                ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                     nullptr);
                At<float>(m_pAnim, 0x34) = -4.0f;
                m_pAnim = nullptr;
            }
            m_bIsFinished = true;
        }
    }
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    void* info = ExtGetWeaponInfo(PedWeaponType(ped), 1);
    if (m_bIsFinished)
        return true;
    if (!(At<uint8>(info, 0x19) & 1))
        return true;
    if (!m_pAnim) {
        StartAnim(ped);
        return false;
    }
    const int32 animId = At<int16>(m_pAnim, 0x44);
    if (static_cast<uint32>(animId - kAnimThrow) > 1)
        return false;
    const float threshold =
        At<float>(info, animId == kAnimThrowFar ? 0x54 : 0x48);
    const float current = At<float>(m_pAnim, 0x38);
    if (current <= threshold)
        return false;
    if (current - At<float>(m_pAnim, 0x40) > threshold)
        return false;
    if (!(At<uint8>(m_pAnim, 0x46) & 1))
        return false;
    if (ExtIsPlayer(ped) & 1) {
        if (m_bButtonReleased) {
            if (m_nButtonCounter >= 0x216)
                m_nButtonCounter = 0x215;
        } else {
            m_nButtonCounter = static_cast<int32>(
                timerMs - static_cast<uint32>(m_nButtonCounter));
            if (m_nButtonCounter >= 0x216)
                m_nButtonCounter = 0x215;
        }
        At<float>(At<void*>(ped, 0x540), 0x38) =
            static_cast<float>(m_nButtonCounter) * 50.0f / 1000.0f;
    }
    CVector* targetPos = &m_vecTargetPos;
    if (m_pTargetEntity)
        m_vecTargetPos = EntityPos(m_pTargetEntity);
    CVector vec = At<CVector>(info, 0x24);
    void* hierarchy = ExtGetAnimHierarchy(At<void*>(ped, 0x20));
    const int32 index = ExtRpHAnimIDGetIndex(
        hierarchy, At<int32>(At<void*>(ped, 0x5C8), 0x18));
    const uint8* matrices = static_cast<const uint8*>(
        ExtRpHAnimHierarchyGetMatrixArray(hierarchy));
    ExtRwV3dTransformPoints(&vec, &vec, 1,
                            matrices + index * 0x40);
    if (IsZero(m_vecTargetPos))
        targetPos = nullptr;
    ExtWeaponFire(PedWeapon(ped), ped, &vec, &vec, nullptr,
                  targetPos, nullptr);
    return false;
}

void Self::StartAnim(CPed* ped) {
    void* info = ExtGetWeaponInfo(PedWeaponType(ped), 1);
    int32 animId;
    float blend;
    if (!m_bStartThrowFinished) {
        animId = kAnimStart;
        blend = 16.0f;
    } else {
        blend = 1000.0f;
        bool far = false;
        if (m_pTargetEntity &&
            DistSq(EntityPos(m_pTargetEntity), EntityPos(ped)) >
                100.0f)
            far = true;
        if (!far && !IsZero(m_vecTargetPos) &&
            DistSq(m_vecTargetPos, EntityPos(ped)) > 100.0f)
            far = true;
        if (far) {
            animId = kAnimThrowFar;
        } else {
            animId = kAnimThrow;
            if (!m_bButtonReleased && PedWeaponType(ped) != 39)
                animId = kAnimThrowFar;
        }
    }
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          At<int32>(info, 0x1C), animId, blend));
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<AnimCallback>(
            &Self::FinishAnimThrowProjectileCB),
        this);
}

bool Self::ControlThrow(bool buttonReleased, CEntity* target,
                        CVector* targetPos) {
    if (m_bIsFinished)
        return true;
    if (buttonReleased && !m_bButtonReleased) {
        m_bButtonReleased = true;
        m_nButtonCounter = static_cast<int32>(
            timerMs - static_cast<uint32>(m_nButtonCounter));
    }
    if (target && target != m_pTargetEntity) {
        if (m_pTargetEntity)
            ExtCleanUpOldReference(m_pTargetEntity,
                                   reinterpret_cast<void**>(
                                       &m_pTargetEntity));
        m_pTargetEntity = target;
        ExtRegisterReference(m_pTargetEntity,
                             reinterpret_cast<void**>(
                                 &m_pTargetEntity));
    }
    if (targetPos)
        m_vecTargetPos = *targetPos;
    return false;
}

void Self::FinishAnimThrowProjectileCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    Self* self = static_cast<Self*>(data);
    if (self->m_bStartThrowFinished)
        self->m_bIsFinished = true;
    else
        self->m_bStartThrowFinished = true;
    self->m_pAnim = nullptr;
}
