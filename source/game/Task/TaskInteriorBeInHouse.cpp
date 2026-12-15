#include "TaskInteriorBeInHouse.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x58C flag qword (bit7 set by CreateNextSubTask;
//   flag name BELUM TERBUKTI), +0x720 ped type int32 (name
//   INFERENSI, as in the other task batches).
// - CTaskInteriorUseInfo (constructed inline, as in the
//   original): +0x18 m_pInteriorInfo, +0x20 m_pInterior,
//   +0x28 m_duration, +0x2C m_doInstantly (DWARF names);
//   bytes 0x2D..0x2F untouched.

namespace {

extern "C" {
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
uint8 ExtFindInteriorInfo(void* group, int32 type,
                          InteriorInfo_t** info,
                          Interior_c** interior)
    asm("_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_t"
        "PP10Interior_c");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtUseInfo[] asm("_ZTV20CTaskInteriorUseInfo")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// (rand() & 0xFFFF) * 2^-16 * scale, truncated (TERAMATI
// constants 1.52587890625e-05f at 0x71354C and the scale at
// each site: 100.0f at 0x738F6C, 25000.0f at 0x760B18).
int32 RandScaled(float scale) {
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * scale);
}

using Self = CTaskInteriorBeInHouse;

// CTaskInteriorUseInfo constructed inline exactly as the
// original does in CreateFirstSubTask/CreateNextSubTask.
CTask* MakeUseInfo(Self* self, int32 duration, uint8 doInstantly) {
    void* task = ExtTaskNew(0x30);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtUseInfo + 0x10;
    At<InteriorInfo_t*>(task, 0x18) = self->m_pCurrInteriorInfo;
    At<Interior_c*>(task, 0x20) = self->m_pCurrInterior;
    At<int32>(task, 0x28) = duration;
    At<uint8>(task, 0x2C) = doInstantly;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskInteriorBeInHouse(InteriorGroup_c* pInteriorGroup)
    : m_pInteriorGroup(pInteriorGroup), m_pCurrInterior(nullptr),
      m_pCurrInteriorInfo(nullptr) {}

Self::~CTaskInteriorBeInHouse() = default;

CTask* Self::Clone() const {
    return new Self(m_pInteriorGroup);
}

int32 Self::GetTaskType() const { return 1402; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    At<uint64>(ped, 0x58C) |= 0x80;
    int32 duration;
    GetInfoForPedToUse(ped, &duration);
    return MakeUseInfo(this, duration, 0);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    int32 duration;
    GetInfoForPedToUse(ped, &duration);
    return MakeUseInfo(this, duration, 1);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::GetInfoForPedToUse(CPed* ped, int32* pDuration) {
    // Only the info pointer is cleared up front, not the
    // interior pointer (quirk, TERAMATI; FindInteriorInfo
    // rewrites both on every call it makes).
    m_pCurrInteriorInfo = nullptr;
    const int32 pedType = At<int32>(ped, 0x720);
    const int32 threshold =
        static_cast<uint32>(pedType - 7) < 10 ? 0 : 90;
    const int32 roll = RandScaled(100.0f);

    if (threshold > roll) {
        // Order chosen by bit0 of a second rand(); the second
        // type is tried only if the first search returns 0.
        if (std::rand() & 1) {
            if (!ExtFindInteriorInfo(m_pInteriorGroup, 3,
                                     &m_pCurrInteriorInfo,
                                     &m_pCurrInterior))
                ExtFindInteriorInfo(m_pInteriorGroup, 4,
                                    &m_pCurrInteriorInfo,
                                    &m_pCurrInterior);
        } else {
            if (!ExtFindInteriorInfo(m_pInteriorGroup, 4,
                                     &m_pCurrInteriorInfo,
                                     &m_pCurrInterior))
                ExtFindInteriorInfo(m_pInteriorGroup, 3,
                                    &m_pCurrInteriorInfo,
                                    &m_pCurrInterior);
        }
        *pDuration = -1;
    }

    if (roll <= 99 && !m_pCurrInteriorInfo) {
        ExtFindInteriorInfo(m_pInteriorGroup, 1,
                            &m_pCurrInteriorInfo, &m_pCurrInterior);
        *pDuration = -1;
    }

    if (roll <= 99 && !m_pCurrInteriorInfo) {
        ExtFindInteriorInfo(m_pInteriorGroup, 5,
                            &m_pCurrInteriorInfo, &m_pCurrInterior);
        // Set whether or not type 5 was found (TERAMATI).
        *pDuration = RandScaled(25000.0f) + 5000;
    }

    if (!m_pCurrInteriorInfo) {
        // Type 1 is searched a second time (quirk, TERAMATI).
        ExtFindInteriorInfo(m_pInteriorGroup, 1,
                            &m_pCurrInteriorInfo, &m_pCurrInterior);
        *pDuration = -1;
        if (!m_pCurrInteriorInfo) {
            ExtFindInteriorInfo(m_pInteriorGroup, 2,
                                &m_pCurrInteriorInfo,
                                &m_pCurrInterior);
            *pDuration = -1;
        }
    }
}
