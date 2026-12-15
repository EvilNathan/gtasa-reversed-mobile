// CTaskSimpleGetUp — see TaskSimpleGetUp.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x6438AC..0x643E70 and 0x64CAD0..0x64CBC4 of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed/CEntity: +0x18 matrix*, +0x20 clump, +0x30 uint16
//     (frame-counter phase seed), +0x32 int16 model index,
//     +0x150 vehicle*, +0x180 vehicle* (blocking vehicle),
//     +0x538 ptr whose +0xC8 is the CEventGroup, +0x584 flag
//     qword (bit 8 read for the damage event), +0x58C flag
//     qword (bit 35 = getting up / damage pending, bit 20),
//     +0x698 uint32 flags (bit 3 set every ProcessPed),
//     +0x6D8 vehicle*.
//   Vehicle (IsPositionClearOfCars result / +0x180): +0x18
//     matrix*, +0x32 int16 model index, +0x5A type byte
//     (low 3 bits compared to 2), +0x734/+0x738 int32
//     (compared to 9 / 2; names BELUM TERBUKTI).
//   CAnimBlendAssociation: +0x28 hierarchy* (float at +0x18
//     is the duration, INFERENSI), +0x34 m_fBlendDelta,
//     +0x38 m_fCurrentTime.
//   CEvent: vtable slot 2 GetEventType, slot 3
//     GetEventPriority (names from Events/EventDamage.h);
//     damage event +0x0D/+0x48 bytes, +0x20 uint32 damage
//     time (layout from Events/EventDamage.h).
//   CPad: +0x110 uint16 (non-zero gates the damage path;
//     name BELUM TERBUKTI).
//   Model info: ms_modelInfoPtrs[modelIndex] +0x30 col model*.

#include "TaskSimpleGetUp.h"

#include "../Core/Timer.h"       // CTimer statics
#include "../Events/EventDamage.h" // CEventDamage layout (0x50)

#include <cstddef>
#include <cstdlib>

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

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// aTempPedColPts in the original (file-local, 0xC9EE90,
// 0x580 bytes up to the next symbol; element type/size
// BELUM TERBUKTI, only its address is passed).
alignas(8) char aTempPedColPts[0x580];

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void* ExtIsPositionClearOfCars(const void* ped)
    asm("_ZN13CPedPlacement21IsPositionClearOfCarsEPK4CPed");
bool ExtIsVehiclePointerValid(void* vehicle)
    asm("_Z21IsVehiclePointerValidP8CVehicle");
void ExtAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
int32 ExtProcessColModels(const void* matrixA, void* colModelA,
                          const void* matrixB, void* colModelB,
                          void* colPoints, void* colPoints2,
                          float* arg, bool flag)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetFirstAssociation(void* clump, uint32 flags)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void ExtDamageCalcCtor(void* self, const void* entity,
                       float damage, int32 weapon, int32 piece,
                       bool arg)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void ExtComputeDamageResponse(void* self, void* ped,
                              void* response, bool arg)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void ExtDamageCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void ExtEventDamageCtor(void* self, void* inflictor,
                        uint32 damageTime, int32 weapon,
                        int32 piece, uint8 hitDir, bool jumped,
                        bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
bool ExtEventDamageAffectsPed(const void* self, void* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
void ExtEventDamageDtor(void* self) asm("_ZN12CEventDamageD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool arg)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"

void ClearPedFlagBit35(CPed* ped) {
    At<uint64>(ped, 0x58C) &= ~uint64(0x800000000);
}

} // namespace

// 0x6438AC. Both bools false (one strh), m_pAnim null; padding
// 0x12..0x17 untouched (quirk, TERAMATI).
CTaskSimpleGetUp::CTaskSimpleGetUp()
    : m_bHasPedGotUp(false), m_bIsFinished(false),
      m_pAnim(nullptr) {}

// 0x6438E4. Only the finish callback is reset; m_pAnim is not
// nulled (TERAMATI).
CTaskSimpleGetUp::~CTaskSimpleGetUp() {
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
}

// 0x64CAD0. Nothing carries over (the original inlines the
// ctor, TERAMATI).
CTask* CTaskSimpleGetUp::Clone() const {
    return new CTaskSimpleGetUp();
}

int32 CTaskSimpleGetUp::GetTaskType() const { return 205; }

// 0x64CB1C. Saves only the type (via the vtable, TERAMATI)
// through a malloc'd copy.
void CTaskSimpleGetUp::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 205)
        ExtClassSerializeError(205, GetTaskType());
}

// 0x643E50. The anim argument is unused; data and
// data->m_pAnim are dereferenced unchecked (quirk, TERAMATI).
void CTaskSimpleGetUp::FinishAnimGetUpCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    CTaskSimpleGetUp* task = static_cast<CTaskSimpleGetUp*>(data);
    CAnimBlendAssociation* anim = task->m_pAnim;
    task->m_bIsFinished = true;
    At<float>(anim, 0x34) = -1000.0f;
    task->m_pAnim = nullptr;
    task->m_bHasPedGotUp = true;
}

// 0x64397C.
bool CTaskSimpleGetUp::MakeAbortable(CPed* ped, int32 priority,
                                     const CEvent* event) {
    if (priority == 2) {
        if (m_pAnim)
            At<float>(m_pAnim, 0x34) = -1000.0f;
        ClearPedFlagBit35(ped);
        return true;
    }
    if (priority != 1)
        return false;

    // Full abort when an anim is live; otherwise abort only
    // if already up or `flag` (the 0x643A84/0x643AC0 tails).
    auto abortOrCheck = [this, ped](bool flag) {
        if (m_pAnim) {
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
            m_bHasPedGotUp = true;
            m_bIsFinished = true;
            ClearPedFlagBit35(ped);
            return true;
        }
        if (m_bHasPedGotUp || flag) {
            ClearPedFlagBit35(ped);
            return true;
        }
        return false;
    };

    if (!event)
        return abortOrCheck(false);

    using GetInt = int32 (*)(const CEvent*);
    const void* vtable = At<void* const>(event, 0);
    const auto getType =
        reinterpret_cast<GetInt>(At<void* const>(vtable, 0x10));
    if (getType(event) != 9) {
        const auto getPriority = reinterpret_cast<GetInt>(
            At<void* const>(vtable, 0x18));
        if (getPriority(event) < 61)
            return false;
        return abortOrCheck(false);
    }
    if (At<uint8>(event, 0x48) && At<uint8>(event, 0x0D))
        return abortOrCheck(true);

    // Damage-time window: abort unless the event is younger
    // than 3 * trunc(ms_fTimeStep / 50 * 1000) ms; the young
    // path checks m_bHasPedGotUp only and never kills the
    // anim (quirk, TERAMATI).
    const uint32 elapsed = CTimer::m_snTimeInMilliseconds -
                           At<uint32>(event, 0x20);
    const float scaled = (CTimer::ms_fTimeStep / 50.0f) * 1000.0f;
    const float window =
        static_cast<float>(static_cast<uint32>(scaled)) * 3.0f;
    if (window < static_cast<float>(elapsed)) {
        if (m_bHasPedGotUp) {
            ClearPedFlagBit35(ped);
            return true;
        }
        return false;
    }
    return abortOrCheck(false);
}

// 0x643AF8.
bool CTaskSimpleGetUp::ProcessPed(CPed* ped) {
    At<uint32>(ped, 0x698) |= 0x8;
    if (m_bIsFinished)
        return true;
    if (!m_pAnim) {
        StartAnim(ped); // result ignored (TERAMATI)
        if (!m_pAnim) {
            // Bit 20 set, bit 35 kept; the +0x584 qword is
            // rewritten unchanged (TERAMATI).
            const uint64 flags584 = At<uint64>(ped, 0x584);
            At<uint64>(ped, 0x584) = flags584;
            At<uint64>(ped, 0x58C) |= 0x100000;
            return false;
        }
    }
    ClearPedFlagBit35(ped);
    if (m_pAnim) {
        const float duration =
            At<float>(At<void*>(m_pAnim, 0x28), 0x18);
        if (At<float>(m_pAnim, 0x38) >= duration * 0.75f)
            return false; // bit 20 not set (TERAMATI)
    }
    const uint64 flags584 = At<uint64>(ped, 0x584);
    At<uint64>(ped, 0x584) = flags584;
    At<uint64>(ped, 0x58C) |= 0x100000;
    return false;
}

// 0x643BB0.
bool CTaskSimpleGetUp::StartAnim(CPed* ped) {
    void* vehicle = ExtIsPositionClearOfCars(ped);
    bool blocked =
        vehicle && At<int32>(vehicle, 0x734) != 9 &&
        At<int32>(vehicle, 0x738) != 2 &&
        vehicle != At<void*>(ped, 0x150) &&
        At<void*>(ped, 0x6D8) != vehicle;
    if (!blocked) {
        void* other = At<void*>(ped, 0x180);
        if (other && (At<uint8>(other, 0x5A) & 0x7) == 2 &&
            At<int32>(other, 0x734) != 9 &&
            At<int32>(other, 0x738) != 2 &&
            ExtIsVehiclePointerValid(other)) {
            if (((CTimer::m_FrameCounter +
                  At<uint16>(ped, 0x30) + 5) &
                 0x7) != 0) {
                blocked = true;
            } else {
                void* pedMatrix = At<void*>(ped, 0x18);
                void* pedCol = At<void*>(
                    modelInfoPtrs[At<int16>(ped, 0x32)], 0x30);
                void* otherMatrix = At<void*>(other, 0x18);
                if (!otherMatrix) {
                    ExtAllocateMatrix(other);
                    ExtUpdateMatrix(
                        static_cast<char*>(other) + 8,
                        At<void*>(other, 0x18));
                    otherMatrix = At<void*>(other, 0x18);
                    other = At<void*>(ped, 0x180);
                }
                void* otherCol = At<void*>(
                    modelInfoPtrs[At<int16>(other, 0x32)], 0x30);
                blocked =
                    ExtProcessColModels(pedMatrix, pedCol,
                                        otherMatrix, otherCol,
                                        aTempPedColPts, nullptr,
                                        nullptr, false) >= 1;
            }
        }
    }

    if (!blocked) {
        void* clump = At<void*>(ped, 0x20);
        At<void*>(ped, 0x180) = nullptr;
        const int32 animId =
            ExtGetFirstAssociation(clump, 0x800) ? 0x73 : 0x70;
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(clump, 0, animId, 1000.0f));
        // No null check on the blend result (quirk, TERAMATI).
        ExtSetFinishCallback(m_pAnim, FinishAnimGetUpCB, this);
        ExtSetPedState(ped, 1);
        return true;
    }

    // Blocked: raise a damage event instead. The inflictor is
    // the IsPositionClearOfCars result even when `other`
    // blocked (possibly null; quirk, TERAMATI).
    At<uint64>(ped, 0x58C) |= uint64(0x800000000);
    float damage;
    if (ExtIsPlayer(ped)) {
        damage = CTimer::ms_fTimeStep;
        if (!(damage > 0.0f))
            return false;
    } else {
        void* pad = ExtGetPad(0);
        if (At<uint16>(pad, 0x110) == 0)
            return false;
        damage = 1000.0f;
    }
    alignas(8) char calculator[0x18]; // DWARF size 0x18
    ExtDamageCalcCtor(calculator, vehicle, damage, 50, 3, false);
    {
        alignas(8) char event[sizeof(CEventDamage)];
        const bool witnessed =
            (At<uint64>(ped, 0x584) >> 8) & 0x1;
        ExtEventDamageCtor(event, vehicle,
                           CTimer::m_snTimeInMilliseconds, 50, 3,
                           0, false, witnessed);
        if (ExtEventDamageAffectsPed(event, ped)) {
            // Response lives at event+0x40
            // (m_pedDamageResponse, TERAMATI).
            ExtComputeDamageResponse(calculator, ped,
                                     event + 0x40, true);
        } else {
            At<uint8>(event, 0x4A) = 1; // m_bDamageCalculated
        }
        ExtEventGroupAdd(
            static_cast<char*>(At<void*>(ped, 0x538)) + 0xC8,
            event, false);
        ExtEventDamageDtor(event);
    }
    ExtDamageCalcDtor(calculator);
    return false;
}
