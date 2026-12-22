#include "TaskComplexPlayHandSignalAnim.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed: +0x32 int16 model
// index, +0x720 int32 ped type. CBaseModelInfo: +0x22 uint16
// ref count (m_numRefs, INFERENSI name). CAnimBlock stride 0x20,
// int16 ref count at +0x12. CStreamingInfo stride 0x14, status
// byte at +0x10 (== 1 means loaded here, INFERENSI). Hand model
// ids 394/395 (396/397 fat); anim-block streaming model id is
// ms_animBlock + 25575. Inline CTaskSimplePlayHandSignalAnim
// layout (its ctor inlined in CreateSubTask): size 0x38, ptr
// +0x10 = 0, flag byte +0x18 with bits 0..2 cleared (rest
// untouched), animId +0x1C, blend +0x20, fat-hands byte +0x24,
// ptrs +0x28/+0x30 = 0; bytes +0x19..0x1B/+0x25..0x27 untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");

void ExtModelAddRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo6AddRefEv");
void ExtModelRemoveRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo9RemoveRefEv");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ExtRemoveModel(int32 model)
    asm("_ZN10CStreaming11RemoveModelEi");
int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
uint8 ExtIkIsArmPointing(void* ik, int32 arm, void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");

void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern char infoForModel[] asm("_ZN10CStreaming16ms_aInfoForModelE");
extern char ikChainMan[] asm("g_ikChainMan");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtSimpleHandSignal[]
    asm("_ZTV29CTaskSimplePlayHandSignalAnim")
    __attribute__((weak));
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

using Self = CTaskComplexPlayHandSignalAnim;

constexpr int32 kAnimBlockModelBase = 25575;

uint16 ModelRefCount(int32 model) {
    return At<uint16>(modelInfoPtrs[model], 0x22);
}
uint8 StreamingStatus(int32 model) {
    return At<uint8>(infoForModel,
                     static_cast<std::size_t>(model) * 0x14 + 0x10);
}

CTask* MakeStandStill(int32 time, bool a) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, a, false, 8.0f);
    return static_cast<CTask*>(task);
}

// One hand model in ControlSubTask: AddRef once loaded (only
// the first time), RequestModel while not loaded (every call,
// even when already referenced; TERAMATI).
bool EnsureHandReferenced(int32 model, bool referenced) {
    if (StreamingStatus(model) == 1) {
        if (!referenced) {
            ExtModelAddRef(modelInfoPtrs[model]);
            return true;
        }
    } else {
        ExtRequestModel(model, 8);
    }
    return referenced;
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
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

int32 Self::ms_animBlock = -1;

Self::CTaskComplexPlayHandSignalAnim(AnimationId animId,
                                     float blendDelta)
    : m_animId(animId), m_fBlendDelta(blendDelta) {
    m_referencedLeft = 0;
    m_referencedRight = 0;
    m_referencedAnims = 0;
    // m_useFatHands deliberately untouched (quirk, TERAMATI).
}

Self::~CTaskComplexPlayHandSignalAnim() {
    // Orig membaca ulang flag byte +0x20 pada tiap cek
    // (disasm 0x5D88B0/0x5D897C/0x5D89A8; batch65 A/B
    // w111_task_dtor_handsignal mut4: bit fat yang diset
    // perekam RemoveRef pertama membuat RemoveRef kanan
    // orig ke model 397, rev lama yang meng-cache
    // left/right sebelum panggilan tetap ke 395). Model
    // kiri/kanan karena itu dihitung ulang sesudah tiap
    // panggilan sink, bukan sekali di awal.
    auto flags = [this]() { return At<uint8>(this, 0x20); };
    if (flags() & 1)
        ExtModelRemoveRef(modelInfoPtrs[(flags() & 8) ? 396 : 394]);
    if (flags() & 2)
        ExtModelRemoveRef(modelInfoPtrs[(flags() & 8) ? 397 : 395]);
    if (flags() & 4) {
        ExtRemoveAnimBlockRef(ms_animBlock);
    } else if (ModelRefCount((flags() & 8) ? 396 : 394) == 0 ||
               ModelRefCount((flags() & 8) ? 397 : 395) == 0) {
        // Ref counts are read after the RemoveRef calls above
        // (TERAMATI). The anim block's streaming model is
        // dropped only when nobody references the block.
        if (ms_animBlock != -1 &&
            At<uint16>(animBlocks,
                       static_cast<std::size_t>(ms_animBlock) *
                               0x20 +
                           0x12) == 0)
            ExtRemoveModel(ms_animBlock + kAnimBlockModelBase);
    }
}

CTask* Self::Clone() const {
    return new Self(m_animId, m_fBlendDelta);
}

int32 Self::GetTaskType() const { return 426; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) { return nullptr; }

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (ExtIkIsArmPointing(ikChainMan, 1, ped) != 0)
        return nullptr;
    if (m_animId == static_cast<AnimationId>(-1)) {
        // Table TERAMATI at 0x75ED30; ped types 10/12/13 (and
        // anything outside 7..14) leave m_animId at -1 and
        // return nullptr.
        static const int32 kAnimForPedType[8] = {
            320, 321, 322, 320, 324, 320, 320, 323};
        const int32 d = At<int32>(ped, 0x720) - 7;
        if (static_cast<uint32>(d) > 7 || ((0x97 >> d) & 1) == 0)
            return nullptr;
        m_animId = static_cast<AnimationId>(kAnimForPedType[d]);
    }
    m_useFatHands = UseFatHands(ped);
    return CreateSubTask(203);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) {
    const int32 leftModel = m_useFatHands ? 396 : 394;
    const int32 rightModel = m_useFatHands ? 397 : 395;
    m_referencedLeft =
        EnsureHandReferenced(leftModel, m_referencedLeft);
    m_referencedRight =
        EnsureHandReferenced(rightModel, m_referencedRight);
    if (m_referencedLeft && m_referencedRight) {
        if (ms_animBlock == -1)
            ms_animBlock = ExtGetAnimBlockIndex("ghands");
        if (StreamingStatus(ms_animBlock + kAnimBlockModelBase) ==
            1) {
            if (!m_referencedAnims) {
                ExtAddAnimBlockRef(ms_animBlock);
                m_referencedAnims = 1;
            }
        } else {
            ExtRequestModel(ms_animBlock + kAnimBlockModelBase, 8);
        }
    }
    // No null check on the subtask (quirk, TERAMATI).
    if (m_referencedAnims && m_pSubTask->GetTaskType() == 203)
        return CreateSubTask(425);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 426) {
        ExtClassSerializeError(426, GetTaskType());
        return;
    }
    SaveValue<int32>(m_animId);
    SaveValue<float>(m_fBlendDelta);
}

CTask* Self::CreateTask() {
    const AnimationId animId =
        static_cast<AnimationId>(LoadValue<int32>());
    const float blendDelta = LoadValue<float>();
    return new Self(animId, blendDelta);
}

CTask* Self::CreateSubTask(int32 type) {
    if (type == 203)
        return MakeStandStill(0, true);
    if (type != 425)
        return nullptr;
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    // (rand() & 0xFFFF) * 2^-16 * 1500, truncated (TERAMATI).
    const int32 time = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 1500.0f);
    ExtSequenceAddTask(sequence, MakeStandStill(time, false));
    void* simple = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(simple);
    At<void*>(simple, 0x10) = nullptr;
    At<uint8>(simple, 0x18) &= 0xF8;
    At<int32>(simple, 0x1C) = m_animId;
    At<float>(simple, 0x20) = m_fBlendDelta;
    At<uint8>(simple, 0x24) = m_useFatHands;
    At<void*>(simple, 0) = vtSimpleHandSignal + 0x10;
    At<void*>(simple, 0x28) = nullptr;
    At<void*>(simple, 0x30) = nullptr;
    ExtSequenceAddTask(sequence, simple);
    return static_cast<CTask*>(sequence);
}

AnimationId Self::GetAnimIdForPed(CPed* ped) {
    // Table TERAMATI at 0x75ED10.
    static const int32 kAnimForPedType[5] = {320, 321, 322, 320,
                                             324};
    const int32 pedType = At<int32>(ped, 0x720);
    const int32 d = pedType - 7;
    if (static_cast<uint32>(d) < 6 && ((0x17 >> d) & 1) != 0)
        return static_cast<AnimationId>(kAnimForPedType[d]);
    return static_cast<AnimationId>(pedType == 14 ? -1 : 323);
}

uint8 Self::UseFatHands(CPed* ped) {
    const int32 model = At<int16>(ped, 0x32);
    return (model == 103 || model == 105 || model == 107) ? 1 : 0;
}
