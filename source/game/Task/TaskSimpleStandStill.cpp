#include "TaskSimpleStandStill.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x20 clump, +0x538 ped intelligence*, +0x540 player
//   data* (int32 at +0x20 zeroed on the first frame), +0x585
//   flag byte (bit 0 = in vehicle, INFERENSI from siblings),
//   +0x587 flag byte (bit 2 = ducking, INFERENSI), +0x630
//   anim group int32, +0x6A4 int32 set to 1 on the first frame
//   (name BELUM TERBUKTI).
// - CAnimBlendAssociation: +0x30 float compared against 0.99f
//   (blend amount, INFERENSI).

namespace {

extern "C" {
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void* ExtGetTaskDuck(const void* intelligence, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
// CVector2D by value travels in s0/s1; two floats match the
// original register use exactly (TERAMATI).
bool ExtControlDuckMove(void* duckTask, float x, float y)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void* ExtRpAnimBlendClumpGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Fence, malloc copy, save, free; the malloc result is not
// null-checked (quirk, TERAMATI).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

using Self = CTaskSimpleStandStill;

} // namespace

const int32 Self::ms_iStandStillTime = 20000;

Self::CTaskSimpleStandStill(int32 duration, bool forever,
                            bool tillStopped,
                            float idleBlendDelta)
    : m_iDuration(duration), m_bForever(forever),
      m_bTillStopped(tillStopped),
      m_fIdleBlendDelta(idleBlendDelta) {
    // Timer zeroed field by field; its pad bytes (0x1E..0x1F)
    // and the class pad (0x22..0x23) stay untouched (quirk).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::~CTaskSimpleStandStill() {}

CTask* Self::Clone() const {
    Self* clone = new Self(m_iDuration, m_bForever, m_bTillStopped,
                           m_fIdleBlendDelta);
    // The original copies the bool pair as one u16, so
    // out-of-range byte values survive the clone (quirk).
    At<uint16>(clone, 0x20) = At<uint16>(const_cast<Self*>(this),
                                         0x20);
    return clone;
}

int32 Self::GetTaskType() const { return 203; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    if (priority == 0) {
        // m_bIsStopped is deliberately not cleared (quirk);
        // ProcessPed's stopped branch re-arms the start time.
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = timeInMilliseconds;
        m_timer.m_iDuration = -1;
    }
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    // First frame: arm the timer (a negative duration never
    // arms it) and, unless the ped flag at +0x585 bit 0 is
    // set, set the move state and start the idle anim / duck
    // control. The common block below then runs as well, so
    // duck control can run twice on the first frame (quirk).
    if (!m_timer.m_bIsActive && m_iDuration >= 0) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = timeInMilliseconds;
        m_timer.m_iDuration = m_iDuration;
        if (!(At<uint8>(ped, 0x585) & 1)) {
            ExtSetMoveState(ped, 1);
            At<int32>(ped, 0x6A4) = 1;
            // GetTaskDuck is called once to test and again to
            // use, the second result unchecked (quirk).
            if ((At<uint8>(ped, 0x587) & 4) &&
                ExtGetTaskDuck(At<void*>(ped, 0x538), false)) {
                ExtControlDuckMove(
                    ExtGetTaskDuck(At<void*>(ped, 0x538), false),
                    0.0f, 0.0f);
            } else {
                // Anim 3 in the ped's anim group (name BELUM
                // TERBUKTI), blended by m_fIdleBlendDelta.
                ExtBlendAnimation(At<void*>(ped, 0x20),
                                  At<int32>(ped, 0x630), 3,
                                  m_fIdleBlendDelta);
            }
            if (void* playerData = At<void*>(ped, 0x540))
                At<int32>(playerData, 0x20) = 0;
        }
    }

    if ((At<uint8>(ped, 0x587) & 4) &&
        ExtGetTaskDuck(At<void*>(ped, 0x538), false)) {
        ExtControlDuckMove(
            ExtGetTaskDuck(At<void*>(ped, 0x538), false), 0.0f,
            0.0f);
        // Ducking skips the SetMoveState call below (quirk).
        if (!m_bTillStopped)
            goto finish;
    } else {
        ExtSetMoveState(ped, 1);
        if (!m_bTillStopped)
            goto finish;
    }

    // m_bTillStopped: finished once anim 3's blend amount
    // passes 0.99f (constant at 0x7134CC, TERAMATI).
    if (void* assoc = ExtRpAnimBlendClumpGetAssociation(
            At<void*>(ped, 0x20), 3)) {
        if (At<float>(assoc, 0x30) > 0.99f)
            return true;
    }

finish:
    if (m_bForever)
        return false;
    if (!m_timer.m_bIsActive)
        return false;
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = timeInMilliseconds;
    }
    // Unsigned comparison, as in the original (cset ls).
    return static_cast<uint32>(m_timer.m_iStartTime +
                               m_timer.m_iDuration) <=
           static_cast<uint32>(timeInMilliseconds);
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site). No fields are
    // saved (quirk).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 203)
        ExtClassSerializeError(203, GetTaskType());
}
