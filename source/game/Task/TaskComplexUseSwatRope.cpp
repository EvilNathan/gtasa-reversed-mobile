#include "TaskComplexUseSwatRope.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x28 flags qword (bit0 set on
// abort/finish); ped +0x68 velocity (3 floats), +0x584 flags
// qword (bit0 cleared on abort, but not on the 1302 finish),
// +0x6AC float compared against 20 in MakeAbortable
// (INFERENSI: health), +0x6C4/+0x6C8 floats (INFERENSI:
// current/desired heading; desired = current + timeStep *
// -0.05 while on the rope); heli +0x4EA byte compared
// against 58 and +0x634 float compared against 0 (names
// BELUM TERBUKTI). The event type is read through vtable
// slot 2 (+0x10) and re-read for every comparison (quirk).
//
// Literal floats in the original where the class statics
// would fit: 0.003 rope speed, -0.05 turn speed, -0.03
// abseil speed and -2.0 (= -ms_fJumpHeight) are immediates /
// literal-pool loads, not loads of ms_f* (TERAMATI); the
// statics are still defined below with their original
// values/symbols.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float speed, int32 taskType, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtFindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
bool ExtFindCoorsAlongRope(uint32 ropeId, float position,
                           CVector* pos, CVector* dir)
    asm("_ZN6CRopes18FindCoorsAlongRopeEjfP7CVectorS1_");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay,
               float volume, uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtAbseil[] asm("_ZTV17CTaskSimpleAbseil")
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

void SetEntityPos(void* entity, const CVector& pos) {
    void* matrix = At<void*>(entity, 0x18);
    uint8* base = matrix ? static_cast<uint8*>(matrix) + 0x30
                         : static_cast<uint8*>(entity) + 0x8;
    *reinterpret_cast<CVector*>(base) = pos;
}

// Abort/finish ped reset: flags bit0 set, velocity zeroed.
// The +0x584 bit0 clear happens on the abort paths only.
void ResetPed(CPed* ped, bool clearFlag584) {
    At<uint64>(ped, 0x28) |= 1;
    if (clearFlag584)
        At<uint64>(ped, 0x584) &= ~uint64(1);
    At<int32>(ped, 0x68) = 0;
    At<uint64>(ped, 0x6C) = 0;
}

int32 EventType(const CEvent* event) {
    using Fn = int32 (*)(const void*);
    void* vtable = At<void*>(event, 0);
    return At<Fn>(vtable, 0x10)(event);
}

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

CTask* MakeNone() {
    void* task = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtNone);
    return static_cast<CTask*>(task);
}

// Inline CTaskSimplePause: +0x10 qword and +0x18 int16
// zeroed, +0x1C int32 = 100000; bytes +0x1A..0x1B keep
// whatever the allocation contained (quirk, TERAMATI).
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint64>(task, 0x10) = 0;
    At<int16>(task, 0x18) = 0;
    SetVTable(task, vtPause);
    At<int32>(task, 0x1C) = 100000;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleAbseil from the RunAnim ctor (group 0,
// anim 152, speed 4, task type 423, name "Abseil").
CTask* MakeAbseil() {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, 152, 4.0f, 423, "Abseil", false);
    SetVTable(task, vtAbseil);
    return static_cast<CTask*>(task);
}

} // namespace

using Self = CTaskComplexUseSwatRope;

const float Self::ms_fJumpHeight = 2.0f;
const float Self::ms_fRopeSpeed = 0.003f;
const float Self::ms_fAbseilSpeed = -0.03f;
const float Self::ms_fAbseilTurnSpeed = -0.05f;

Self::CTaskComplexUseSwatRope(int32 ropeId)
    : m_iRopeID(ropeId),
      m_fPositionAlongRope(0.0f),
      m_bAbseilingFromHeli(0),
      m_pHeli(nullptr) {}

Self::CTaskComplexUseSwatRope(int32 ropeId, CHeli* heli)
    : m_iRopeID(ropeId),
      m_fPositionAlongRope(0.0f),
      m_bAbseilingFromHeli(1),
      m_pHeli(heli) {
    // Unconditional, even for a null heli (quirk, TERAMATI).
    ExtRegisterReference(m_pHeli,
                         reinterpret_cast<void**>(&m_pHeli));
}

Self::~CTaskComplexUseSwatRope() {
    if (m_bAbseilingFromHeli && m_pHeli)
        ExtCleanUpOldReference(
            m_pHeli, reinterpret_cast<void**>(&m_pHeli));
}

CTask* Self::Clone() const {
    if (m_bAbseilingFromHeli)
        return new Self(m_iRopeID, m_pHeli);
    return new Self(m_iRopeID);
}

int32 Self::GetTaskType() const { return 108; }

bool Self::IsInterruptable(const CPed*) const { return false; }

bool Self::AbortUrgently(CPed*) { return false; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority != 2 && EventType(event) != 10 &&
        EventType(event) != 52 && EventType(event) != 58 &&
        EventType(event) != 66 && EventType(event) != 64 &&
        EventType(event) != 73 && EventType(event) != 41 &&
        At<float>(ped, 0x6AC) >= 20.0f)
        return false;
    // m_pSubTask is dereferenced unchecked (quirk, TERAMATI).
    if (!m_pSubTask->MakeAbortable(ped, priority, event))
        return false;
    ResetPed(ped, true);
    return true;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    switch (m_pSubTask->GetTaskType()) {
    case 200:
    case 202:
        return CreateSubTask(1302, ped);
    case 423:
        return CreateSubTask(202, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 200:
        return MakeNone();
    case 202:
        return MakePause();
    case 423:
        return MakeAbseil();
    case 1302:
        ResetPed(ped, false);
        return nullptr;
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed*) { return MakeAbseil(); }

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_bAbseilingFromHeli) {
        const void* heli = m_pHeli;
        const bool heliOk = heli && At<uint8>(heli, 0x4EA) != 58 &&
                            At<float>(heli, 0x634) > 0.0f;
        if (!heliOk &&
            m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            ResetPed(ped, true);
            return nullptr;
        }
    }
    CTask* subTask = m_pSubTask;
    const int32 type = subTask->GetTaskType();
    if (type != 423 && type != 202)
        return subTask;
    CVector groundPos = EntityPos(ped);
    ExtFindZCoorForPed(&groundPos);
    if (!(EntityPos(ped).z - 2.0f < groundPos.z)) {
        // Still high enough: advance along the rope. The
        // position is advanced even if the rope lookup then
        // fails (quirk, TERAMATI).
        m_fPositionAlongRope += timerTimeStep * 0.003f;
        CVector ropePos;
        if (ExtFindCoorsAlongRope(
                static_cast<uint32>(m_iRopeID),
                m_fPositionAlongRope, &ropePos, nullptr)) {
            SetEntityPos(ped, ropePos);
            At<float>(ped, 0x6C8) =
                At<float>(ped, 0x6C4) + timerTimeStep * -0.05f;
            At<float>(ped, 0x70) = -0.03f;
            ExtPedSay(ped, 177, 0, 1.0f, 0, 0, 0);
            return subTask;
        }
    }
    if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return MakeNone();
    return subTask;
}
