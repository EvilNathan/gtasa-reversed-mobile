#include "TaskInteriorUseInfo.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - InteriorInfo_t: +0x00 type (uint8 read), +0x01 beingUsed,
//   +0x20 pNoCollisionEntity (canonical Core/Interior.h).
// - Interior_c: +0x18 m_pInteriorGroup.
// - CPed: +0x180 entity ptr written by MakeAbortable /
//   ControlSubTask / the CreateNextSubTask failure path, and
//   +0x538 intelligence ptr whose +0x28 is the current task
//   (names BELUM TERBUKTI; the +0x18 byte of that task is set
//   in the type-9 path, name BELUM TERBUKTI).
// The SitInChair/LieInBed/SitAtDesk/GoToInfo subtasks are
// constructed inline exactly as in the original (base ctor
// call, field stores, weak vtable reference, padding left
// untouched); their own ctors were cross-checked at
// 0x641FB0/0x642784/0x642E68/0x6415F8 and store the same
// fields (LieInBed's first bool only selects anim 0x151 vs
// 0x154 at +0x44, TERAMATI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blendDelta, bool a)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtRunTimedAnimCtor(void* self, int32 group, int32 anim,
                         float blendDelta, float speed,
                         int32 duration, bool a)
    asm("_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId"
        "11AnimationIdffib");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
bool ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
uint8 ExtAreAnimsLoaded(void* manager, int32 groupType)
    asm("_ZN17InteriorManager_c14AreAnimsLoadedEi");
void* ExtGetPed(void* group, int32 index)
    asm("_ZN15InteriorGroup_c6GetPedEi");
void ExtPedSay(void* ped, uint16 phrase, uint32 a, float volume,
               uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");

extern char interiorMan asm("g_interiorMan");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtGoToInfo[] asm("_ZTV21CTaskInteriorGoToInfo")
    __attribute__((weak));
extern char vtSitInChair[] asm("_ZTV23CTaskInteriorSitInChair")
    __attribute__((weak));
extern char vtLieInBed[] asm("_ZTV21CTaskInteriorLieInBed")
    __attribute__((weak));
extern char vtSitAtDesk[] asm("_ZTV22CTaskInteriorSitAtDesk")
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

using Self = CTaskInteriorUseInfo;

void SetVTable(void* obj, const char* vtable) {
    At<const void*>(obj, 0) = vtable + 0x10;
}

// Shared inline construction of SitInChair (0x48, byte +0x20),
// LieInBed (0x48, byte +0x21, anim id at +0x44) and SitAtDesk
// (0x50, byte +0x20, extra zeroed tail). Padding bytes the
// original does not store stay untouched (quirk, TERAMATI).
CTask* MakeInteriorSimple(std::size_t size, const char* vtable,
                          const Self& self, std::size_t byteOff,
                          int32 animId) {
    void* task = ExtTaskNew(size);
    ExtTaskSimpleCtor(task);
    At<int32>(task, 0x10) = self.m_duration;
    At<void*>(task, 0x18) = self.m_pInteriorInfo;
    At<uint8>(task, byteOff) = self.m_doInstantly;
    At<void*>(task, 0x28) = nullptr;
    At<int32>(task, 0x30) = -1;
    At<uint64>(task, 0x34) = 0; // stur xzr, +0x34..0x3B
    At<uint16>(task, 0x3C) = 0;
    if (size == 0x50) { // SitAtDesk tail (timers/flags zeroed)
        At<uint64>(task, 0x40) = 0;
        At<uint16>(task, 0x48) = 0;
        At<uint16>(task, 0x4C) = 0;
        At<uint8>(task, 0x4E) = 0;
    } else {
        At<uint16>(task, 0x40) = 0;
        At<uint8>(task, 0x42) = 0;
        if (animId >= 0)
            At<int32>(task, 0x44) = animId;
    }
    SetVTable(task, vtable);
    return static_cast<CTask*>(task);
}

CTask* MakeStandStill(int32 time, bool a) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, a, false, 8.0f);
    return static_cast<CTask*>(task);
}

CTask* MakeRunAnim(int32 group, int32 anim) {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, group, anim, 4.0f, false);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskInteriorUseInfo(InteriorInfo_t* pInteriorInfo,
                           Interior_c* pInterior, int32 duration,
                           uint8 doInstantly)
    : m_pInteriorInfo(pInteriorInfo), m_pInterior(pInterior),
      m_duration(duration), m_doInstantly(doInstantly) {
    // m_pad2D stays untouched (quirk, TERAMATI).
}

Self::~CTaskInteriorUseInfo() {
    if (m_pInteriorInfo)
        At<uint8>(m_pInteriorInfo, 0x1) = 0; // beingUsed
    // m_pInteriorInfo is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    return new Self(m_pInteriorInfo, m_pInterior, m_duration,
                    m_doInstantly);
}

int32 Self::GetTaskType() const { return 1400; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // Neither m_pInteriorInfo nor m_pSubTask is null-checked
    // (quirk, TERAMATI).
    if (At<void*>(m_pInteriorInfo, 0x20))
        At<void*>(ped, 0x180) = nullptr;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    if (!m_pInteriorInfo)
        return nullptr;
    At<uint8>(m_pInteriorInfo, 0x1) = 1; // beingUsed
    void* task = ExtTaskNew(0x30);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0x18) = m_pInteriorInfo;
    At<void*>(task, 0x20) = m_pInterior;
    At<uint8>(task, 0x28) = m_doInstantly;
    SetVTable(task, vtGoToInfo);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pInteriorInfo)
        return nullptr;
    if (void* entity = At<void*>(m_pInteriorInfo, 0x20))
        At<void*>(ped, 0x180) = entity;
    return m_pSubTask;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pInteriorInfo)
        return nullptr; // ped untouched on this path (quirk)
    // m_pSubTask is dereferenced with no null check (quirk).
    if (m_pSubTask->GetTaskType() != 1401)
        goto fail;
    switch (At<uint8>(m_pInteriorInfo, 0x0)) { // type
    case 1:
        return MakeInteriorSimple(0x48, vtSitInChair, *this,
                                  0x20, -1);
    case 2:
        return MakeStandStill(9999999, false);
    case 3:
        return MakeInteriorSimple(0x48, vtLieInBed, *this, 0x21,
                                  0x151);
    case 4:
        return MakeInteriorSimple(0x48, vtLieInBed, *this, 0x21,
                                  0x154);
    case 5: {
        if (!ExtAreAnimsLoaded(&interiorMan, 0))
            goto fail;
        void* task = ExtTaskNew(0x40);
        // Blend delta 1000.0f when doInstantly, else 4.0f;
        // speed 4.0f either way (TERAMATI fcsel).
        ExtRunTimedAnimCtor(task, 0x54, 0x15A,
                            m_doInstantly ? 1000.0f : 4.0f, 4.0f,
                            m_duration, false);
        return static_cast<CTask*>(task);
    }
    case 6:
        return MakeInteriorSimple(0x50, vtSitAtDesk, *this, 0x20,
                                  -1);
    case 7:
        if (!ExtAreAnimsLoaded(&interiorMan, 2))
            goto fail;
        return MakeStandStill(5000, false);
    case 8:
        if (!ExtAreAnimsLoaded(&interiorMan, 1))
            goto fail;
        ExtPedSay(ped, 0xBC, 0, 1.0f, 0, 0, 0);
        return MakeRunAnim(0x56, 0x145);
    case 9: {
        if (!ExtAreAnimsLoaded(&interiorMan, 1))
            goto fail;
        void* group = At<void*>(m_pInterior, 0x18);
        void* otherPed = ExtGetPed(group, 0);
        void* intelligence = At<void*>(otherPed, 0x538);
        CTask* otherTask = At<CTask*>(intelligence, 0x28);
        if (otherTask->GetTaskType() != 1405)
            goto fail;
        At<uint8>(otherTask, 0x18) = 1;
        ExtPedSay(ped, 0xBD, 0, 1.0f, 0, 0, 0);
        void* sequence = ExtTaskNew(0x70);
        ExtSequenceCtor(sequence);
        CTask* runAnim = MakeRunAnim(0x56, 0x146);
        ExtSequenceAddTask(sequence, runAnim);
        return static_cast<CTask*>(sequence);
    }
    case 10:
        return MakeStandStill(0, true);
    default:
        goto fail;
    }
fail:
    if (At<void*>(m_pInteriorInfo, 0x20))
        At<void*>(ped, 0x180) = nullptr;
    return nullptr;
}
