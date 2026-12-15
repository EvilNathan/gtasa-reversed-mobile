#include "TaskSimpleStealthKill.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.
//   CPed: clump +0x20, intelligence +0x538, flags qword +0x584
//     (bit 8 passed to the damage event; name BELUM TERBUKTI),
//     extractedVelocity +0x634/+0x638, IK flags word +0x698
//     (bit 3 set in ProcessPed; name BELUM TERBUKTI), desired
//     heading +0x6C8, weapon slots +0x730 stride 0x20 (weapon
//     type first word), current weapon slot int8 +0x8DC.
//   CEntity placement: matrix ptr +0x18; position is matrix
//     +0x30, or entity +0x08 when there is no matrix.
//   CAnimBlendAssociation: float +0x34 (written -1000.0f on
//     priority-2 abort; name BELUM TERBUKTI), anim id int16
//     +0x44.
//   CEvent: vtable slot 2 = GetEventType, source entity
//     +0x18 (INFERENSI name; the pointer compare is TERAMATI).
//   CEventDamage (stack, 0x50): flags byte +0x2D (bit 2 =
//     anim added, INFERENSI name), anim group +0x30, anim id
//     +0x34, anim blend speed +0x38, anim play speed +0x3C,
//     damage response +0x40.
//   CPedDamageResponseCalculator is a 0x18 stack object.
//   CAnimManager::ms_aAnimAssocGroups points to 0x20-stride
//     group entries whose first qword is the anim block ptr;
//     block byte +0x10 is the loaded flag (INFERENSI name).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetDeleteCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtSetFinishCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
extern char ExtDefaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtDamageCalculatorCtor(void* self, const void* inflictor,
                             float rawDamage, int32 weaponUsed,
                             int32 hitZone, bool jumpedOut)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void ExtDamageCalculatorDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void ExtComputeDamageResponse(void* self, void* ped,
                              void* response, bool speak)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void ExtEventDamageCtor(void* self, void* inflictor,
                        uint32 damageTime, int32 weaponUsed,
                        int32 hitZone, uint8 pedHitDir,
                        bool jumpedOut, bool witnessedInVehicle)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void ExtEventDamageDtor(void* self)
    asm("_ZN12CEventDamageD1Ev");
bool ExtEventDamageAffectsPed(const void* self, void* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");

extern float ExtTimerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ExtTimerMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* ExtAnimAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern float ExtStealthKillDamage
    asm("_ZN28CPedDamageResponseCalculator21ms_fStealthKillDamageE");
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

// Current weapon type of a ped: slot int8 at +0x8DC, slots at
// +0x730 with stride 0x20, type is the first word. No range
// check on the slot (quirk, TERAMATI).
int32 CurrentWeaponType(void* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return At<int32>(ped, 0x730 + slot * 0x20);
}

using Self = CTaskSimpleStealthKill;

} // namespace

Self::CTaskSimpleStealthKill(bool bAttacker, CPed* pPed,
                             AssocGroupId nAnimGroup)
    : m_bAttacker(bAttacker), m_pOtherPed(pPed),
      m_nAnimGroup(nAnimGroup), m_bIsFinished(false),
      m_bAnimAdded(false), m_pAnim(nullptr),
      m_nWaitForAnimCounter(0) {
    if (m_pOtherPed)
        ExtRegisterReference(
            m_pOtherPed,
            reinterpret_cast<void**>(&m_pOtherPed));
}

Self::~CTaskSimpleStealthKill() {
    // Delete callback (not finish) is reset to the default;
    // neither m_pOtherPed nor m_pAnim is cleared here (quirk,
    // TERAMATI).
    if (m_pOtherPed)
        ExtCleanUpOldReference(
            m_pOtherPed,
            reinterpret_cast<void**>(&m_pOtherPed));
    if (m_pAnim)
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
}

CTask* Self::Clone() const {
    // Only attacker/other/group are copied; the rest is fresh
    // (quirk, TERAMATI; the ctor is inlined into Clone in the
    // target, and allocation is CTask::operator new(0x38)).
    return new Self(m_bAttacker, m_pOtherPed, m_nAnimGroup);
}

int32 Self::GetTaskType() const { return 1027; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* event) {
    if (priority == 1) {
        // The attacker can never abort at priority 1. The
        // victim can only when the death anim (350) is running
        // and the event is a damage event (type 9) sourced
        // from the other ped (TERAMATI).
        if (m_bAttacker || !m_pAnim || !event)
            return false;
        if (At<uint16>(m_pAnim, 0x44) != 350)
            return false;
        using GetEventTypeFn = int32 (*)(const void*);
        const auto getEventType = reinterpret_cast<GetEventTypeFn>(
            At<void* const*>(event, 0)[2]);
        if (getEventType(event) != 9)
            return false;
        if (At<void* const>(event, 0x18) != m_pOtherPed)
            return false;
        m_bIsFinished = true;
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
        return true;
    }
    if (priority == 2) {
        if (m_pAnim) {
            At<float>(m_pAnim, 0x34) = -1000.0f;
            ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
        }
        m_bIsFinished = true;
        return true;
    }
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pOtherPed)
        return true;
    if (!m_pAnim) {
        if (!m_bAttacker)
            ExtSetPedState(ped, 56);
        ManageAnim(ped);
        // No anim yet (group still loading): once an anim has
        // been added before, just wait; before that, fall
        // through to the heading update with no anim (quirk,
        // TERAMATI).
        if (!m_pAnim && m_bAnimAdded)
            return false;
    }

    At<uint32>(ped, 0x698) |= 8;

    const void* otherMatrix = At<void* const>(m_pOtherPed, 0x18);
    const void* otherPos =
        otherMatrix
            ? static_cast<const uint8*>(otherMatrix) + 0x30
            : reinterpret_cast<const uint8*>(m_pOtherPed) + 0x8;
    const void* pedMatrix = At<void* const>(ped, 0x18);
    const void* pedPos =
        pedMatrix ? static_cast<const uint8*>(pedMatrix) + 0x30
                  : reinterpret_cast<const uint8*>(ped) + 0x8;
    const float dx = At<float>(otherPos, 0) - At<float>(pedPos, 0);
    const float dy = At<float>(otherPos, 4) - At<float>(pedPos, 4);
    const float dz = At<float>(otherPos, 8) - At<float>(pedPos, 8);

    float heading;
    if (m_bAttacker) {
        // Keep roughly 1 unit from the victim: extracted
        // velocity y is the excess distance, capped by the
        // timestep (TERAMATI).
        const float dist =
            __builtin_sqrtf(dx * dx + dy * dy + dz * dz) - 1.0f;
        if (__builtin_fabsf(dist) > 0.02f) {
            At<float>(ped, 0x634) = 0.0f;
            At<float>(ped, 0x638) = __builtin_fminf(
                dist, ExtTimerTimeStep * 0.05f);
        }
        heading = atan2f(-dx, dy);
    } else {
        // The victim only turns while anim 349 (or no anim at
        // all) is running; with anim 350 it stands still and
        // the flags bit above has already been set (quirk,
        // TERAMATI).
        if (m_pAnim && At<uint16>(m_pAnim, 0x44) != 349)
            return false;
        heading = atan2f(dx, -dy);
    }
    At<float>(ped, 0x6C8) = heading;
    return false;
}

void Self::ManageAnim(CPed* ped) {
    // The group index is zero-extended before scaling (quirk,
    // TERAMATI): a negative group reads far past the array.
    void* block = At<void*>(ExtAnimAssocGroups,
                            static_cast<uint32>(m_nAnimGroup) *
                                0x20);
    if (!block || !At<uint8>(block, 0x10)) {
        // fcvtzu in the target: saturates to 0 / UINT32_MAX
        // instead of the C++ cast's undefined behaviour.
        const float increment =
            ExtTimerTimeStep / 50.0f * 1000.0f;
        m_nWaitForAnimCounter +=
            increment > 0.0f
                ? (increment >= 4294967296.0f
                       ? 0xFFFFFFFFu
                       : static_cast<uint32>(increment))
                : 0u;
        if (m_nWaitForAnimCounter >= 10001)
            m_bIsFinished = true;
        return;
    }

    if (m_bAttacker) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), m_nAnimGroup,
                              348, 8.0f));
    } else if (!m_bAnimAdded) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), m_nAnimGroup,
                              349, 8.0f));
    } else {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), m_nAnimGroup,
                              350, 8.0f));

        alignas(8) uint8 calculator[0x18];
        ExtDamageCalculatorCtor(
            calculator, m_pOtherPed, ExtStealthKillDamage,
            CurrentWeaponType(m_pOtherPed), 3, false);

        alignas(8) uint8 event[0x50];
        ExtEventDamageCtor(
            event, m_pOtherPed, ExtTimerMilliseconds,
            CurrentWeaponType(m_pOtherPed), 3, 0, false,
            (At<uint64>(ped, 0x584) >> 8) & 1);

        if (ExtEventDamageAffectsPed(event, ped)) {
            ExtComputeDamageResponse(calculator, ped, event + 0x40,
                                     true);
            At<int32>(event, 0x30) = m_nAnimGroup;
            At<int32>(event, 0x34) = 350;
            At<float>(event, 0x38) = 8.0f;
            At<float>(event, 0x3C) = 1.0f;
            At<uint8>(event, 0x2D) |= 4;
            void* eventGroup =
                static_cast<uint8*>(At<void*>(ped, 0x538)) + 0xC8;
            ExtEventGroupAdd(eventGroup, event, false);
        }
        ExtEventDamageDtor(event);
        ExtDamageCalculatorDtor(calculator);
    }

    // No null check on the blend result (quirk, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&FinishAnimStealthKillCB), this);
    m_bAnimAdded = true;
}

void Self::FinishAnimStealthKillCB(
    CAnimBlendAssociation* association, void* data) {
    // (animId | 2) == 350: anim 348 (attacker) and 350
    // (victim death) finish the task, anim 349 does not, so
    // the victim task survives to add the second anim. No
    // null checks (quirk, TERAMATI).
    Self* self = static_cast<Self*>(data);
    if ((At<int16>(association, 0x44) | 2) == 350)
        self->m_bIsFinished = true;
    self->m_pAnim = nullptr;
}
