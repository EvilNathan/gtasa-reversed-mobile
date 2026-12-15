#include "TaskSimplePlayHandSignalAnim.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed: RpClump* at +0x20,
// int8 index at +0x8DC selecting a 0x20-stride record whose int32
// at +0x730 gates the anim group (field names BELUM TERBUKTI).
// CHandObject: RpClump* at +0x20. CAnimBlendStaticAssociation:
// hierarchy pointer at +0x18. Hand models 394/395 (396/397 fat),
// CHandObject allocation 0x218 bytes.

namespace {

extern "C" {
uint8 ExtIkIsArmPointing(void* ik, int32 arm, void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
void* ExtGetEntityHolding(void* ped)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetAnimAssociation(int32 group, int32 anim)
    asm("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId");
void* ExtAddAnimation(void* clump, void* hierarchy, int32 flags)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClumpP19CAnimBlendHierarchyi");
void* ExtObjectNew(std::size_t size) asm("_ZN7CObjectnwEm");
void ExtHandObjectCtor(void* self, int32 model, void* ped,
                       bool isLeft)
    asm("_ZN11CHandObjectC1EiP4CPedb");
void ExtWorldAdd(void* entity) asm("_ZN6CWorld3AddEP7CEntity");
void ExtWorldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");

void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern char ikChainMan[] asm("g_ikChainMan");
extern uint16 nNoTempObjects asm("_ZN7CObject14nNoTempObjectsE");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimplePlayHandSignalAnim;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
// Byte fields are saved straight from their address (no malloc).
void SaveByte(const void* data) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(const_cast<void*>(data), 1);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

Self::CTaskSimplePlayHandSignalAnim(AnimationId animId,
                                   float blendDelta,
                                   uint8 useFatHands,
                                   bool holdLastFrame)
    : CTaskSimpleAnim(holdLastFrame), m_animId(animId),
      m_fBlendDelta(blendDelta),
      m_useFatHands(useFatHands != 0), m_pLeftHand(nullptr),
      m_pRightHand(nullptr) {}

Self::~CTaskSimplePlayHandSignalAnim() {
    // Each hand: Remove, then the deleting destructor (vtable
    // slot 1) on the reloaded pointer, then nNoTempObjects-- —
    // the decrement runs whenever the hand was non-null on entry,
    // even if Remove nulled the slot (TERAMATI). The slot itself
    // is never cleared here (quirk).
    CHandObject** hands[2] = {&m_pLeftHand, &m_pRightHand};
    for (CHandObject** slot : hands) {
        if (!*slot)
            continue;
        ExtWorldRemove(*slot);
        if (*slot) {
            void** vtable = At<void**>(*slot, 0);
            reinterpret_cast<void (*)(void*)>(vtable[1])(*slot);
        }
        --nNoTempObjects;
    }
    // CTaskSimpleAnim anim cleanup + CTaskSimple dtor run as the
    // base destructor (inlined in the target, TERAMATI).
}

CTask* Self::Clone() const {
    Self* clone = new Self(m_animId, m_fBlendDelta,
                           m_useFatHands ? 1 : 0,
                           m_bHoldLastFrame != 0);
    // The inlined ctor in Clone stores the useFatHands byte raw,
    // without the ctor's 0/1 normalization (quirk, TERAMATI).
    std::memcpy(&clone->m_useFatHands, &m_useFatHands, 1);
    return clone;
}

int32 Self::GetTaskType() const { return 425; }

bool Self::ProcessPed(CPed* ped) {
    if (ExtIkIsArmPointing(ikChainMan, 1, ped) != 0)
        return true;
    if (m_bIsFinished)
        return true;
    if (m_pAnim)
        return m_bIsFinished != 0;
    if (nNoTempObjects > 148)
        return true;
    StartAnim(ped);
    return m_bIsFinished != 0;
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    return CTaskSimpleAnim::MakeAbortable(ped, priority, event);
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 425) {
        ExtClassSerializeError(425, GetTaskType());
        return;
    }
    SaveValue<int32>(m_animId);
    SaveValue<float>(m_fBlendDelta);
    SaveByte(&m_useFatHands);
    const uint8 holdLastFrame = m_bHoldLastFrame;
    SaveByte(&holdLastFrame);
}

CTask* Self::CreateTask() {
    const AnimationId animId =
        static_cast<AnimationId>(LoadValue<int32>());
    const float blendDelta = LoadValue<float>();
    // Quirk (TERAMATI): Serialize writes useFatHands then
    // holdLastFrame, but CreateTask feeds the first loaded byte
    // to holdLastFrame and the second to useFatHands — the two
    // flags swap on a save/load round trip.
    const uint8 firstByte = LoadValue<uint8>();
    const uint8 secondByte = LoadValue<uint8>();
    return new Self(animId, blendDelta, secondByte,
                    firstByte != 0);
}

void Self::StartAnim(CPed* ped) {
    // Random signal anim 320..324: 320 + trunc((rand() & 0xFFFF)
    // * 2^-16 * 5.0f) (TERAMATI; m_animId is not used here).
    const int32 signalAnim =
        320 + static_cast<int32>(
                  static_cast<float>(std::rand() & 0xFFFF) *
                  1.52587890625e-05f * 5.0f);

    // Group 78 when holding something / left arm pointing / the
    // ped record field is nonzero, else group 77. Only group 77
    // also creates the right hand (TERAMATI).
    bool bothHands = false;
    if (!ExtGetEntityHolding(ped) &&
        ExtIkIsArmPointing(ikChainMan, 0, ped) == 0) {
        const int8 index = At<int8>(ped, 0x8DC);
        const int32 field = At<int32>(
            static_cast<uint8*>(static_cast<void*>(ped)) +
                static_cast<std::ptrdiff_t>(index) * 0x20,
            0x730);
        bothHands = field == 0;
    }
    const int32 group = bothHands ? 77 : 78;

    // No null check on the blend result before SetFinishCallback
    // (quirk, TERAMATI); a previous m_pAnim/hands are overwritten
    // without cleanup if StartAnim runs twice (quirk).
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(ped, 0x20), group, signalAnim, m_fBlendDelta));
    TaskSimpleAnimDetail::ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&CTaskSimpleAnim::FinishRunAnimCB),
        this);

    if (m_animId == static_cast<AnimationId>(-1))
        return;

    // One hand: allocate + construct (slot stored before the
    // null check, so a failed allocation overwrites the old
    // pointer with null), Add to world, play m_animId from the
    // hand group, count as a temp object. No null check on the
    // association (quirk, TERAMATI).
    auto createHand = [this, ped](CHandObject*& slot, int32 model,
                                  bool isLeft, int32 handGroup) {
        void* hand = ExtObjectNew(0x218);
        ExtHandObjectCtor(hand, model, ped, isLeft);
        slot = static_cast<CHandObject*>(hand);
        if (!hand)
            return;
        ExtWorldAdd(hand);
        void* association = ExtGetAnimAssociation(handGroup, m_animId);
        ExtAddAnimation(At<void*>(hand, 0x20),
                        At<void*>(association, 0x18), 0);
        ++nNoTempObjects;
    };

    createHand(m_pLeftHand, m_useFatHands ? 396 : 394, true, 79);
    if (!bothHands)
        return;
    if (m_animId == static_cast<AnimationId>(-1))
        return;
    createHand(m_pRightHand, m_useFatHands ? 397 : 395, false, 80);
}
