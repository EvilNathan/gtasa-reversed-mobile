#include "TaskComplexSitDownThenIdleThenStandUp.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Inline subtask layouts
// (their ctors inlined here, TERAMATI):
// - CTaskSimpleStandStill 0x28: time +0x10 = 100, zero qword
//   +0x14..0x1B, u16 +0x1C = 0, u16 +0x20 = 0, float +0x24 =
//   8.0f; bytes +0x1E..0x1F and +0x22..0x23 untouched.
// - CTaskSimpleSitDown / CTaskSimpleStandUp 0x20: byte +0x10 =
//   m_sitOnStep, byte +0x11 = 0, ptr +0x18 = 0; bytes
//   +0x12..0x17 untouched.
// - CTaskSimpleSitIdle 0x30: byte +0x10 = m_sitOnStep,
//   int +0x14 = m_iDuration, zero +0x18..0x27, u16 +0x28 = 0;
//   bytes +0x11..0x13 and +0x2A..0x2F untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGetAnimationBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

extern uint8 useDataFence asm("UseDataFence");
// CAnimBlock array, stride 0x20, m_loaded byte at +0x10
// (TERAMATI; layout cross-checked with AnimBlendAssocGroup.h).
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtStandStill[] asm("_ZTV21CTaskSimpleStandStill")
    __attribute__((weak));
extern char vtSitDown[] asm("_ZTV18CTaskSimpleSitDown")
    __attribute__((weak));
extern char vtSitIdle[] asm("_ZTV18CTaskSimpleSitIdle")
    __attribute__((weak));
extern char vtStandUp[] asm("_ZTV18CTaskSimpleStandUp")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskComplexSitDownThenIdleThenStandUp;

} // namespace

const int32 Self::ms_iDuration = 20000;

namespace {

// Inline CTaskSimpleStandStill(100, false, false, 8.0f).
CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtTaskSimpleCtor(task);
    At<int32>(task, 0x10) = 100;
    std::memset(static_cast<uint8*>(task) + 0x14, 0, 8);
    At<uint16>(task, 0x1C) = 0;
    At<uint16>(task, 0x20) = 0;
    At<float>(task, 0x24) = 8.0f;
    At<void*>(task, 0) = vtStandStill + 0x10;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleSitDown(m_sitOnStep) or
// CTaskSimpleStandUp(m_sitOnStep); identical stores,
// only the vtable differs (TERAMATI).
CTask* MakeSitDownOrStandUp(const Self* self, char* vtable) {
    void* task = ExtTaskNew(0x20);
    const uint8 sitOnStep = self->m_sitOnStep;
    ExtTaskSimpleCtor(task);
    At<uint8>(task, 0x10) = sitOnStep;
    At<uint8>(task, 0x11) = 0;
    At<void*>(task, 0x18) = nullptr;
    At<void*>(task, 0) = vtable + 0x10;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleSitIdle(m_iDuration, m_sitOnStep).
CTask* MakeSitIdle(const Self* self) {
    void* task = ExtTaskNew(0x30);
    const int32 duration = self->m_iDuration;
    const uint8 sitOnStep = self->m_sitOnStep;
    ExtTaskSimpleCtor(task);
    At<uint8>(task, 0x10) = sitOnStep;
    At<int32>(task, 0x14) = duration;
    At<void*>(task, 0x18) = nullptr;
    At<void*>(task, 0x20) = nullptr;
    At<uint16>(task, 0x28) = 0;
    At<void*>(task, 0) = vtSitIdle + 0x10;
    return static_cast<CTask*>(task);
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
// The two uint8 fields are saved straight from the object, no
// malloc copy (TERAMATI).
void SaveField(uint8* field) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(field, 1);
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

Self::CTaskComplexSitDownThenIdleThenStandUp(
    int32 duration, uint8 sitOnStep, uint8 doInstantly)
    : m_iDuration(duration), m_sitOnStep(sitOnStep),
      m_doInstantly(doInstantly), m_animsReferenced(0) {}

Self::~CTaskComplexSitDownThenIdleThenStandUp() {
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(
            ExtGetAnimationBlockIndex("attractors"));
        m_animsReferenced = 0;
    }
}

CTask* Self::Clone() const {
    // m_animsReferenced is not copied: the clone starts at 0
    // and takes its own ref in ControlSubTask (TERAMATI).
    return new Self(m_iDuration, m_sitOnStep,
                    m_doInstantly);
}

int32 Self::GetTaskType() const { return 223; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 2)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    m_iDuration = 0;
    m_pSubTask->MakeAbortable(ped, 0, event);
    return false;
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    switch (m_pSubTask->GetTaskType()) {
    case 203: // CTaskSimpleStandStill
        if (m_sitOnStep && !m_animsReferenced)
            return MakeStandStill();
        if (m_doInstantly)
            return MakeSitIdle(this);
        return MakeSitDownOrStandUp(this, vtSitDown);
    case 220: // CTaskSimpleSitDown
        return CreateSubTask(221);
    case 221: // CTaskSimpleSitIdle
        return CreateSubTask(222);
    case 222: // CTaskSimpleStandUp
        return CreateSubTask(1302); // nullptr: task ends
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    return MakeStandStill();
}

CTask* Self::ControlSubTask(CPed* /*ped*/) {
    if (!m_animsReferenced && m_sitOnStep) {
        const int32 index =
            ExtGetAnimationBlockIndex("attractors");
        // Exact == 1 compare on m_loaded, and the index is used
        // unchecked (quirks, TERAMATI).
        if (At<uint8>(animBlocks,
                      static_cast<std::size_t>(
                          static_cast<std::ptrdiff_t>(index) *
                              0x20 +
                          0x10)) == 1) {
            ExtAddAnimBlockRef(index);
            m_animsReferenced = 1;
        } else {
            ExtRequestModel(index + 25575, 8);
        }
    }
    return m_pSubTask;
}

CTask* Self::CreateSubTask(int32 type) {
    switch (type) {
    case 222:
        return MakeSitDownOrStandUp(this, vtStandUp);
    case 221:
        return MakeSitIdle(this);
    case 220:
        return MakeSitDownOrStandUp(this, vtSitDown);
    default:
        return nullptr;
    }
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 223) {
        ExtClassSerializeError(223, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iDuration);
    SaveField(&m_sitOnStep);
    SaveField(&m_doInstantly);
}

CTask* Self::CreateTask() {
    const int32 duration = LoadValue<int32>();
    const uint8 sitOnStep = LoadValue<uint8>();
    const uint8 doInstantly = LoadValue<uint8>();
    return new Self(duration, sitOnStep, doInstantly);
}
