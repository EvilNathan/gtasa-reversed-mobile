#include "TaskSimpleOnEscalator.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise. Raw
// field offsets used here:
// - CPed +0x6C8 desired-heading float (name INFERENSI from
//   siblings), +0x6F8 m_pEntityStandingOn (name from
//   Peds/Ped.h via Events/EventEscalator.cpp).
// - CEntity +0x32 m_nModelIndex (int16, loaded
//   sign-extended), +0x68/+0x6C move-speed x/y floats
//   (CPhysical m_vecMoveSpeed; names INFERENSI from
//   siblings).
// The ped pointer is dereferenced without a null check,
// as in the original.

// Model-index globals, uint16 (size 2 in the locked
// build): MI_ESCALATORSTEP @ 0x886290, MI_ESCALATORSTEP8
// @ 0x886292 (TERAMATI addresses/sizes; both 0xFFFF in the
// file image, assigned when models load, INFERENSI).
extern uint16 MI_ESCALATORSTEP;
extern uint16 MI_ESCALATORSTEP8;

namespace {

extern "C" {
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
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

using Self = CTaskSimpleOnEscalator;

} // namespace

CTask* Self::Clone() const {
    // Ctor re-run in the original (inlined there: base
    // fields reset to (0, true, false, 8.0f), timer zeroed,
    // pad bytes untouched); nothing is copied from the
    // source object (quirk, TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 1308; }

bool Self::ProcessPed(CPed* ped) {
    // Base first, result discarded (quirk, TERAMATI): the
    // stand-still anim/move-state upkeep still runs, but
    // only the escalator-step test below decides whether
    // this task finishes.
    CTaskSimpleStandStill::ProcessPed(ped);

    void* standingOn = At<void*>(ped, 0x6F8);
    if (!standingOn)
        return true;
    // Sign-extended int16 model index vs zero-extended
    // uint16 globals (quirk TERAMATI, see header); the
    // int promotion of both sides reproduces it exactly.
    const int16 modelIndex = At<int16>(standingOn, 0x32);
    if (modelIndex != MI_ESCALATORSTEP &&
        modelIndex != MI_ESCALATORSTEP8)
        return true;

    // On a step: face along the step's move speed and keep
    // standing (false). Only x/y are read; z is ignored.
    At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(
            At<float>(standingOn, 0x68),
            At<float>(standingOn, 0x6C), 0.0f, 0.0f));
    return false;
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site). No fields are
    // saved (quirk).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1308)
        ExtClassSerializeError(1308, GetTaskType());
}
