// CTaskSimpleArrestPed — see TaskSimpleArrestPed.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x658C0C..0x659014 and 0x65D9A8/0x65DA08 (Clone /
// GetTaskType) of the locked target build. Reversed, NOT
// verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position,
//     +0x14 float overwritten with the heading angle when
//     there is no matrix, +0x18 matrix* (position at
//     matrix+0x30), +0x20 clump (cop only).
//   CPed: +0x540 ptr to a struct whose +0x10 pointer slot
//     is filled with the cop when empty (arrested ped,
//     only when cop type == 6 and arrested type <= 1;
//     struct identity BELUM TERBUKTI), +0x54C int32 ped
//     state (compared to 63, the value StartAnim sets),
//     +0x585 byte bit 0 = in vehicle, +0x58C flag qword
//     bit 6 set by StartAnim / cleared by MakeAbortable
//     (surrendering, INFERENSI), +0x678 embedded CPedIK,
//     +0x6C4/+0x6C8 heading floats (both set to the same
//     angle), +0x720 int32 ped type (cop == 6, arrested
//     <= 1 unsigned; value names BELUM TERBUKTI), +0x730
//     weapon slots (0x20 stride, current slot int8 at
//     +0x8DC).
//   CAnimBlendAssociation: +0x30 float passed to
//     PointGunAtPosition, +0x34 blend delta float (set to
//     -1000.0f on priority-2 abort), +0x46 flags uint16
//     (bit 0 set by StartAnim).
//   CEvent: vtable slot 2 = GetEventType (cf.
//     Events/Event.h); type 9 is CEventDamage, whose
//     +0x0D byte is m_bWitnessedFirstHand and +0x48 byte
//     is m_pedDamageResponse.m_bKilled (layout from
//     Events/EventDamage.h).
// External bool results are tested exactly as the
// original does (bit 0 only), so they are declared
// returning uint32 here. Neither ped nor the arrested ped
// is null-checked where the original does not check it
// (quirk).

#include "TaskSimpleArrestPed.h"

#include <cstddef>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) +
                                 offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void ExtSetFinishCallback(void* anim, AnimCallback cb,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_Pv"
        "ES1_");
void ExtSetDeleteCallback(void* anim, AnimCallback cb,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_Pv"
        "ES1_");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
uint32 ExtIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
uint32 ExtCanSetPedState(const void* ped)
    asm("_ZN4CPed14CanSetPedStateEv");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
// Declared int32 like the sibling task TUs; the mangled
// name carries no return type and the result is unused.
int32 ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
             uint8 d, uint8 e) asm("_ZN4CPed3SayEtjfhhh");
void ExtGetBonePosition(void* ped, float* pos, uint32 bone,
                        bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
uint32 ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
int32 ExtGiveWeapon(void* ped, int32 type, uint32 ammo,
                    bool flag)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
void ExtSetCurrentWeapon(void* ped, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void ExtMatrixSetRotate(void* matrix, float x, float y, float z)
    asm("_ZN7CMatrix9SetRotateEfff");
void ExtPointGunAtPosition(void* pedIK, const float* pos,
                           float arg)
    asm("_ZN6CPedIK18PointGunAtPositionERK7CVectorf");
} // extern "C"

// CEvent vtable slot 2 (GetEventType).
int32 EventType(const CEvent* event) {
    using Fn = int32 (*)(const void*);
    const Fn* vtable = At<const Fn*>(event, 0);
    return vtable[2](event);
}

} // namespace

CTaskSimpleArrestPed::CTaskSimpleArrestPed(CPed* arrestedPed)
    : m_pArrestedPed(arrestedPed),
      m_bIsFinished(false),
      m_pAnim(nullptr) {
    if (m_pArrestedPed) {
        ExtRegisterReference(
            m_pArrestedPed,
            reinterpret_cast<void**>(&m_pArrestedPed));
    }
}

CTaskSimpleArrestPed::~CTaskSimpleArrestPed() {
    if (m_pAnim) {
        // The anim itself is not deleted and m_pAnim is not
        // cleared; only its finish callback is reset to the
        // default (quirk, TERAMATI).
        ExtSetFinishCallback(m_pAnim, &ExtDefaultAnimCB,
                             nullptr);
    }
    if (m_pArrestedPed) {
        ExtCleanUpOldReference(
            m_pArrestedPed,
            reinterpret_cast<void**>(&m_pArrestedPed));
    }
    // m_pArrestedPed is re-read after the cleanup, exactly
    // as the original does, so a cleanup that nulls the
    // member also skips the state restore below.
    if (m_pAnim && m_pArrestedPed &&
        (ExtIsPlayer(m_pArrestedPed) & 1) == 0 &&
        (At<uint8>(m_pArrestedPed, 0x585) & 1) != 0 &&
        At<int32>(m_pArrestedPed, 0x54C) == 63) {
        ExtSetPedState(m_pArrestedPed, 50);
    }
}

CTask* CTaskSimpleArrestPed::Clone() const {
    // Fresh task: m_bIsFinished/m_pAnim start cleared by
    // the ctor, only the arrested ped carries over.
    return new CTaskSimpleArrestPed(m_pArrestedPed);
}

int32 CTaskSimpleArrestPed::GetTaskType() const {
    return 1100;
}

bool CTaskSimpleArrestPed::MakeAbortable(CPed* /*ped*/,
                                         int32 priority,
                                         const CEvent* event) {
    if (priority == 2) {
        if (m_pAnim) {
            At<float>(m_pAnim, 0x34) = -1000.0f;
            ExtSetFinishCallback(m_pAnim, &ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
        }
        return true;
    }
    if (!event || EventType(event) != 9) {
        return false;
    }
    // CEventDamage: not killed, or not witnessed first
    // hand, still aborts but leaves the arrested ped alone.
    if (At<uint8>(event, 0x48) == 0 ||
        At<uint8>(event, 0x0D) == 0) {
        return true;
    }
    // m_pArrestedPed dereferenced unchecked (quirk).
    const bool inVehicle =
        (At<uint8>(m_pArrestedPed, 0x585) & 1) != 0;
    ExtSetPedState(m_pArrestedPed, inVehicle ? 50 : 0);
    At<uint64>(m_pArrestedPed, 0x58C) &= ~uint64{0x40};
    return true;
}

void CTaskSimpleArrestPed::FinishAnimArrestPedCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    CTaskSimpleArrestPed* self =
        static_cast<CTaskSimpleArrestPed*>(data);
    self->m_bIsFinished = true;
    self->m_pAnim = nullptr;
}

void CTaskSimpleArrestPed::StartAnim(CPed* ped) {
    // Blend result dereferenced unchecked (quirk).
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 139, 4.0f));
    At<uint16>(m_pAnim, 0x46) |= 1;
    ExtSetDeleteCallback(m_pAnim, &FinishAnimArrestPedCB, this);
    if ((ExtIsPlayer(m_pArrestedPed) & 1) != 0) {
        ExtSay(ped, 13, 0, 1.0f, 1, 1, 1);
    }
    if ((ExtCanSetPedState(m_pArrestedPed) & 1) != 0) {
        ExtSetPedState(m_pArrestedPed, 63);
    }
    if (At<int32>(ped, 0x720) == 6 &&
        At<uint32>(m_pArrestedPed, 0x720) <= 1) {
        void* holder = At<void*>(m_pArrestedPed, 0x540);
        if (At<void*>(holder, 0x10) == nullptr) {
            At<void*>(holder, 0x10) = ped;
            ExtRegisterReference(
                ped, &At<void*>(holder, 0x10));
        }
    }
    At<uint64>(m_pArrestedPed, 0x58C) |= 0x40;
    // The original also loads the flag qword at +0x584 and
    // stores it back unchanged (compiler artifact of the
    // flag struct, TERAMATI); kept for fidelity, no
    // observable effect.
    At<uint64>(m_pArrestedPed, 0x584) =
        At<uint64>(m_pArrestedPed, 0x584);
    ExtSetPedState(ped, 49);
}

bool CTaskSimpleArrestPed::ProcessPed(CPed* ped) {
    if (m_bIsFinished) {
        return false;
    }
    if (!m_pAnim) {
        const int8 slot = At<int8>(ped, 0x8DC);
        const void* weapon =
            static_cast<const char*>(static_cast<const void*>(ped)) +
            slot * 0x20 + 0x730;
        if ((ExtIsTypeMelee(weapon) & 1) != 0) {
            ExtGiveWeapon(ped, 22, 10, false);
            ExtSetCurrentWeapon(ped, 22);
        }
        StartAnim(ped);
        return false;
    }
    // Quirk (TERAMATI): when m_pArrestedPed is null the
    // original still runs the heading/gun-pointing path
    // with whatever the bone-position buffer happened to
    // contain; bonePos is deliberately left uninitialised
    // on that path to mirror it. Host tests do not assert
    // values from that path.
    float bonePos[3];
    if (m_pArrestedPed) {
        ExtGetBonePosition(m_pArrestedPed, bonePos, 3, false);
    }
    const void* matrix = At<void*>(ped, 0x18);
    const float* pedPos =
        matrix ? &At<float>(matrix, 0x30)
               : &At<float>(ped, 0x08);
    const float angle = ExtGetRadianAngleBetweenPoints(
        bonePos[0], bonePos[1], pedPos[0], pedPos[1]);
    At<float>(ped, 0x6C8) = angle;
    At<float>(ped, 0x6C4) = angle;
    if (void* m = At<void*>(ped, 0x18)) {
        const float px = At<float>(m, 0x30);
        const float py = At<float>(m, 0x34);
        const float pz = At<float>(m, 0x38);
        ExtMatrixSetRotate(m, 0.0f, 0.0f, angle);
        At<float>(m, 0x30) += px;
        At<float>(m, 0x34) += py;
        At<float>(m, 0x38) += pz;
    } else {
        At<float>(ped, 0x14) = angle;
    }
    ExtPointGunAtPosition(
        static_cast<char*>(static_cast<void*>(ped)) + 0x678,
        bonePos, At<float>(m_pAnim, 0x30));
    return false;
}
