#include "TaskComplexGoToAttractor.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x08 inline position (matrix ptr at +0x18, position
// at matrix+0x30), ped +0x58C flag qword (bit21 tested and
// cleared here; name BELUM TERBUKTI), ped +0x6C4/+0x6C8
// heading floats (INFERENSI names). Inline subtasks:
// CTaskComplexGoToPointAndStandStill (0x38) move state
// +0x18, target +0x1C, radius +0x28, slow-down +0x2C, flag
// byte +0x30; CTaskSimpleSlideToCoord (0x90) zeroed
// +0x54..+0x5D, m_vPos +0x74, m_fHeading +0x80, m_fSpeed
// +0x84, flag byte +0x88 (bit0 set, bit1 cleared, rest
// kept; DWARF names m_bFirstTime/m_bRunningAnim INFERENSI
// for the two bits).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
bool ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void* ExtGetPedAttractorManager()
    asm("_Z22GetPedAttractorManagerv");
bool ExtBroadcastArrival(void* manager, void* ped,
                         void* attractor)
    asm("_ZN20CPedAttractorManager16BroadcastArrivalEP4CPed"
        "P13CPedAttractor");
void* ExtGetHeadOfQueue(const void* attractor)
    asm("_ZNK13CPedAttractor14GetHeadOfQueueEv");
void ExtFindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtTaskSimpleAnimCtor(void* self, bool holdLastFrame)
    asm("_ZN15CTaskSimpleAnimC2Eb");

// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing the
// vtables, so the subtask vtable pointer reads as 0x10.
extern char vtGoToPointAndStandStill[]
    asm("_ZTV34CTaskComplexGoToPointAndStandStill")
    __attribute__((weak));
extern char vtSlideToCoord[] asm("_ZTV23CTaskSimpleSlideToCoord")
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

constexpr uint64 kPedFlagBit = uint64(1) << 21; // ped+0x58C

} // namespace

CTaskComplexGoToAttractor::CTaskComplexGoToAttractor(
    CPedAttractor* attractor, const CVector& attractPos,
    float attractHeading, float attractTime, int32 slot,
    int32 moveState)
    : m_pAttractor(attractor), m_vAttractPos(attractPos),
      m_fAttractHeading(attractHeading),
      m_fAttractTime(attractTime), m_iSlot(slot),
      m_iMoveState(moveState) {}

CTaskComplexGoToAttractor::~CTaskComplexGoToAttractor() = default;

CTask* CTaskComplexGoToAttractor::Clone() const {
    return new CTaskComplexGoToAttractor(
        m_pAttractor, m_vAttractPos, m_fAttractHeading,
        m_fAttractTime, m_iSlot, m_iMoveState);
}

int32 CTaskComplexGoToAttractor::GetTaskType() const {
    return 915;
}

bool CTaskComplexGoToAttractor::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    // No null check in the original (quirk, TERAMATI).
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* CTaskComplexGoToAttractor::CreateNextSubTask(CPed* ped) {
    ExtBroadcastArrival(ExtGetPedAttractorManager(), ped,
                        m_pAttractor);
    if (At<uint8>(ped, 0x58E) & 0x20) {
        if (ExtGetHeadOfQueue(m_pAttractor) != ped)
            At<uint64>(ped, 0x58C) &= ~kPedFlagBit;
    }
    return nullptr;
}

CTask* CTaskComplexGoToAttractor::CreateFirstSubTask(CPed* ped) {
    // Attractor vtable slot 0 (GetType), called before the
    // flag test even though the teleport path ignores it.
    using GetTypeFn = int32 (*)(const void*);
    const int32 attractorType =
        reinterpret_cast<GetTypeFn*>(
            At<void*>(m_pAttractor, 0))[0](m_pAttractor);

    if (At<uint8>(ped, 0x58E) & 0x20) {
        // Teleport straight to the attract position.
        ExtFindZCoorForPed(&m_vAttractPos);
        void* matrix = At<void*>(ped, 0x18);
        if (matrix)
            At<CVector>(matrix, 0x30) = m_vAttractPos;
        else
            At<CVector>(ped, 0x8) = m_vAttractPos;
        At<float>(ped, 0x6C8) = m_fAttractHeading;
        At<float>(ped, 0x6C4) = m_fAttractHeading;
        void* task = ExtTaskNew(0x28);
        // Time is a literal 0, not m_fAttractTime (quirk).
        ExtStandStillCtor(task, 0, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }

    const int32 moveState =
        attractorType == 4 ? 6 : m_iMoveState;
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);

    // CTaskComplexGoToPointAndStandStill, constructed inline
    // in the original; target fields are only written when
    // they differ from the uninitialised allocation contents
    // (quirk, TERAMATI).
    void* goTo = ExtTaskNew(0x38);
    ExtTaskComplexCtor(goTo);
    At<void*>(goTo, 0) = vtGoToPointAndStandStill + 0x10;
    At<int32>(goTo, 0x18) = moveState;
    At<uint8>(goTo, 0x30) &= 0xE4;
    if (At<float>(goTo, 0x1C) != m_vAttractPos.x ||
        At<float>(goTo, 0x20) != m_vAttractPos.y ||
        At<float>(goTo, 0x24) != m_vAttractPos.z ||
        At<float>(goTo, 0x2C) != 2.0f) {
        At<CVector>(goTo, 0x1C) = m_vAttractPos;
        At<float>(goTo, 0x28) = 0.5f;
        At<float>(goTo, 0x2C) = 2.0f;
        At<uint8>(goTo, 0x30) |= 0x4;
    }
    ExtSequenceAddTask(sequence, goTo);

    // CTaskSimpleSlideToCoord, constructed inline in the
    // original on a CTaskSimpleAnim(false) base.
    void* slide = ExtTaskNew(0x90);
    ExtTaskSimpleAnimCtor(slide, false);
    At<uint64>(slide, 0x54) = 0;
    At<uint16>(slide, 0x5C) = 0;
    At<void*>(slide, 0) = vtSlideToCoord + 0x10;
    At<uint8>(slide, 0x88) =
        static_cast<uint8>((At<uint8>(slide, 0x88) & 0xFC) | 0x1);
    At<CVector>(slide, 0x74) = m_vAttractPos;
    At<float>(slide, 0x80) = m_fAttractHeading;
    At<float>(slide, 0x84) = 0.5f;
    ExtSequenceAddTask(sequence, slide);

    return static_cast<CTask*>(sequence);
}

CTask* CTaskComplexGoToAttractor::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}
