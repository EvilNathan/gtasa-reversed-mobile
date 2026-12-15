#include "TaskInteriorBeInOffice.h"

#include <cstdlib> // rand (rand@LIBC in the original)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - InteriorInfo_t: +0x00 type (uint8 read; canonical layout
//   in Core/Interior.h).
// - CPed: +0x58C flag qword, bit7 set by CreateNextSubTask
//   (name BELUM TERBUKTI).
// The CTaskInteriorUseInfo subtask is constructed inline
// exactly as in the original (base ctor call, field stores,
// weak vtable reference, pad bytes 0x2D..0x2F untouched); its
// own ctor at 0x6419F4 stores the same fields (cross-checked
// in TaskInteriorUseInfo.cpp).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
uint8 ExtFindInteriorInfo(void* group, int32 type, void** info,
                          void** interior)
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

using Self = CTaskInteriorBeInOffice;

// (rand() & 0xFFFF) * (1/65536), the original's fraction roll
// (constants 0x71354C = 1.52587890625e-05f, TERAMATI).
float RandFraction() {
    return static_cast<float>(rand() & 0xFFFF) *
           1.52587890625e-05f;
}

CTask* MakeUseInfo(const Self& self, int32 duration,
                   uint8 doInstantly) {
    void* task = ExtTaskNew(0x30);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0x18) = self.m_pCurrInteriorInfo;
    At<void*>(task, 0x20) = self.m_pCurrInterior;
    At<int32>(task, 0x28) = duration;
    At<uint8>(task, 0x2C) = doInstantly;
    At<const void*>(task, 0) = vtUseInfo + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskInteriorBeInOffice(InteriorGroup_c* group)
    : m_pInteriorGroup(group), m_pCurrInterior(nullptr),
      m_pCurrInteriorInfo(nullptr) {}

Self::~CTaskInteriorBeInOffice() {}

CTask* Self::Clone() const {
    return new Self(m_pInteriorGroup);
}

int32 Self::GetTaskType() const { return 1403; }

void Self::GetInfoForPedToUse(int32* duration) {
    if (m_pCurrInteriorInfo &&
        At<uint8>(m_pCurrInteriorInfo, 0x0) == 6) {
        ExtFindInteriorInfo(m_pInteriorGroup, 7,
                            reinterpret_cast<void**>(
                                &m_pCurrInteriorInfo),
                            reinterpret_cast<void**>(
                                &m_pCurrInterior));
        // 5000.0f (0x74B378) scale, +5000 base (TERAMATI).
        *duration =
            static_cast<int32>(5000.0f * RandFraction()) + 5000;
        if (m_pCurrInteriorInfo)
            return;
        // Type-7 search found nothing: fall into the type-6
        // loop below (quirk, TERAMATI).
    }
    for (;;) {
        ExtFindInteriorInfo(m_pInteriorGroup, 6,
                            reinterpret_cast<void**>(
                                &m_pCurrInteriorInfo),
                            reinterpret_cast<void**>(
                                &m_pCurrInterior));
        // Percent roll: >20 (of 0..99) gives duration -1,
        // otherwise 25000.0f (0x760B18) scale +5000.
        if (static_cast<int32>(RandFraction() * 100.0f) > 20)
            *duration = -1;
        else
            *duration =
                static_cast<int32>(25000.0f * RandFraction()) +
                5000;
        if (m_pCurrInteriorInfo)
            return;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    At<uint64>(ped, 0x58C) |= 0x80;
    int32 duration;
    GetInfoForPedToUse(&duration);
    return MakeUseInfo(*this, duration, 0);
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    int32 duration;
    GetInfoForPedToUse(&duration);
    return MakeUseInfo(*this, duration, 1);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }
